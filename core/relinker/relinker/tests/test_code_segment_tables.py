from pathlib import Path
import struct
import subprocess
import sys
import tempfile

from test_guest_symbol_names import importing_executable

PT_LOAD = 1
PT_DYNAMIC = 2
PT_GNU_EH_FRAME = 0x6474E550
TEXT = 0x10000
PADDING = b"\xcc"
RETURN = bytes.fromhex("c3")
EXTRQ = bytes.fromhex("66 0f 78 c1 08 08")
LOWERED = EXTRQ + RETURN
NUMBERED_SYSCALL = bytes.fromhex("b8 14 00 00 00 0f 05 c3")
SYSCALL = bytes.fromhex("89 f8 0f 05 c3")
ROW = bytes.fromhex("0f 05 37 a5 0f 79 11 22 33 44 55 66 77 88 99 aa")
UNDECODABLE_START = bytes.fromhex("0f 78 33 1e 77 0f 0f 3c 0f 78 33 1e 77 0f 0f 3d")
DECODABLE_START = bytes.fromhex("3c 14 a9 18 d4 30 e7 79 01 b6 ed 5f fc 95 37 a5")
RETURNING_START = bytes.fromhex("3c 14 79 01 c3 5f fc 95 37 a5 11 22 33 44 55 66")
CALLING_START = bytes.fromhex("e8 0b 00 00 00 5f fc 95 37 a5 11 22 33 44 55 66")
TARGETS = (("linux", []), ("windows", ["--windows"]), ("macos", ["--macos"]))
FORBIDDEN = "Forbidden syscall instruction at code offset %#x"


def table(size, start=UNDECODABLE_START):
    return (start + ROW * (size // len(ROW)))[:size]


def lea(label):
    return lambda address, labels: b"\x48\x8d\x05" + struct.pack("<i", labels[label] - (address + 7)) + RETURN


def call(label):
    return lambda address, labels: b"\xe8" + struct.pack("<i", labels[label] - (address + 5)) + RETURN


def align(value, alignment):
    return (value + alignment - 1) & -alignment


def assemble(parts):
    labels = {}
    address = TEXT
    zeroes = {name: 0 for name, _, _ in parts}
    for name, _, content in parts:
        labels[name] = address
        address = align(address + len(content(address, zeroes) if callable(content) else content), 16)
    text = b""
    functions = []
    for name, unwound, content in parts:
        code = content(labels[name], labels) if callable(content) else content
        text = text.ljust(labels[name] - TEXT, PADDING) + code
        if unwound:
            functions.append((labels[name], len(code)))
    return text, functions, labels


def unwind(address, functions):
    header_size = 12 + len(functions) * 8
    frames = address + align(header_size, 8)
    cie = b"\0\0\0\0\x01zR\0\x01\x78\x10\x01\x1b\0\0\0"
    data = struct.pack("<I", len(cie)) + cie
    entries = []
    for function, size in functions:
        entry = frames + len(data)
        entries.append((function, entry))
        data += struct.pack("<IIiiI", 16, len(data) + 4, function - (entry + 8), size, 0)
    header = struct.pack("<BBBBiI", 1, 0x1B, 0x03, 0x3B, frames - (address + 4), len(functions))
    header += b"".join(struct.pack("<ii", function - address, entry - address) for function, entry in entries)
    return header.ljust(align(header_size, 8), b"\0") + data + bytes(4), header_size


def module(parts, exported=(), pointed=()):
    text, functions, labels = assemble(parts)
    frames_address = align(TEXT + len(text), 0x1000)
    frames, header_size = unwind(frames_address, functions)
    data_address = align(frames_address + len(frames), 0x1000)
    names = b"\0" + b"".join(name.encode() + b"\0" for name in exported)
    symbols = bytes(24)
    for name in exported:
        symbols += struct.pack("<IBBHQQ", names.index(b"\0" + name.encode() + b"\0") + 1, 0x10, 0, 1, labels[name], 0)
    count = len(exported) + 1
    symbols_address = data_address + 0x100
    names_address = symbols_address + len(symbols)
    hash_address = align(names_address + len(names), 8)
    relocations_address = align(hash_address + 12 + 4 * count, 8)
    slots_address = relocations_address + 24 * len(pointed)
    relocations = b"".join(struct.pack("<QQq", slots_address + index * 8, 8, labels[name]) for index, name in enumerate(pointed))
    tags = [(5, names_address), (10, len(names)), (6, symbols_address), (11, 24), (4, hash_address),
            (7, relocations_address), (8, len(relocations)), (9, 24), (0, 0)]
    data = b"".join(struct.pack("<qQ", *tag) for tag in tags).ljust(0x100, b"\0") + symbols + names
    data = data.ljust(hash_address - data_address, b"\0") + struct.pack("<III", 1, count, 0) + bytes(4 * count)
    data = data.ljust(relocations_address - data_address, b"\0") + relocations + bytes(8 * len(pointed) + 8)
    segments = ((PT_LOAD, 5, TEXT, text, 0x1000), (PT_LOAD, 4, frames_address, frames, 0x1000),
                (PT_LOAD, 6, data_address, data, 0x1000), (PT_DYNAMIC, 6, data_address, data[:len(tags) * 16], 8),
                (PT_GNU_EH_FRAME, 4, frames_address, frames[:header_size], 4))
    image = bytearray(b"\x7fELF\x02\x01\x01" + bytes(9))
    image += struct.pack("<HHIQQQIHHHHHH", 3, 62, 1, labels[parts[0][0]], 64, 0, 0, 64, 56, len(segments), 64, 0, 0)
    for kind, flags, address, content, alignment in segments:
        image += struct.pack("<IIQQQQQQ", kind, flags, address, address, address, len(content), len(content), alignment)
    for _, _, address, content, _ in segments[:3]:
        image = image.ljust(address, b"\0") + content
    return bytes(image), labels


def finish(name, result, converted, expected_error):
    if expected_error is None:
        assert result.returncode == 0 and converted, (name, result.stdout, result.stderr)
    else:
        assert result.returncode == 2 and not converted and expected_error in result.stderr, (
            name, result.returncode, result.stdout, result.stderr)


def run(relinker, work, name, image, flags, expected_error=None):
    source = work / (name + ".elf")
    output = work / (name + ".out")
    source.write_bytes(image)
    result = subprocess.run([str(relinker), "--skip-sce-module", *flags, str(source), str(output)],
                            capture_output=True, text=True, timeout=30)
    finish(name, result, output.exists(), expected_error)
    return output.read_bytes() if expected_error is None else b""


def run_module(relinker, work, name, image, flags, expected_error=None):
    case = work / name
    (case / "sce_module").mkdir(parents=True)
    (case / "input.elf").write_bytes(importing_executable([]))
    (case / "sce_module" / "libExample.prx").write_bytes(image)
    result = subprocess.run([str(relinker), *flags, str(case / "input.elf"), str(case / "output.exe")],
                            capture_output=True, text=True, timeout=30)
    converted = case / "app0" / "sce_module" / "libExample.prx.guest.prx"
    finish(name, result, converted.exists(), expected_error)
    return converted.read_bytes() if expected_error is None else b""


def with_table(size, start=UNDECODABLE_START, reader="before", last=False, routine=LOWERED):
    content = table(size, start)
    parts = [("entry", True, lea("table") if reader == "before" else RETURN), ("table", False, content),
             ("routine", False, routine)]
    if last:
        parts.insert(0, ("caller", True, call("routine")))
    else:
        parts.append(("caller", True, call("routine")))
    if reader == "after":
        parts.append(("reader", True, lea("table")))
    if reader == "outside":
        parts.insert(0, ("reader", True, lea("table")))
    return module(parts)


ACCEPTED = (
    ("large", with_table(0x11000)),
    ("large-decodable-start", with_table(0x11000, DECODABLE_START, "after")),
    ("read-by-following-function", with_table(0x1000, reader="after")),
    ("read-by-earlier-function", with_table(0x1000, reader="outside")),
    ("last-gap", with_table(0x1000, last=True)),
    ("last-gap-large", with_table(0x11000, last=True)),
    ("decodable-start", with_table(0x1000, DECODABLE_START)),
)


def stub(content, first=(), following=(), exported=(), pointed=()):
    parts = [("entry", True, lea("stub")), *first, ("stub", False, content), *following]
    return module(parts, exported, pointed)


TABLE_BEFORE = (("reader", True, lea("table")), ("table", False, table(0x11000)))
END = (("last", True, RETURN),)


def refused():
    for body, number in ((NUMBERED_SYSCALL, 5), (SYSCALL, 2)):
        kind = "numbered" if number == 5 else "unnumbered"
        for place, following in (("before-function", END), ("last-gap", ())):
            yield f"{kind}-stub-{place}", stub(body, (), following), "stub", number
            yield f"{kind}-stub-after-table-{place}", stub(body, TABLE_BEFORE, following), "stub", number
        unread = [("entry", True, lea("table")), ("table", False, table(0x1000, DECODABLE_START)), ("stub", False, body), *END]
        yield f"{kind}-exported-stub-after-table", module(unread, exported=("stub",)), "stub", number
        yield f"{kind}-pointed-stub-after-table", module(unread, pointed=("stub",)), "stub", number
    yield "unreferenced-numbered-stub-after-table", module(
        [("entry", True, lea("table")), ("table", False, table(0x1000, DECODABLE_START)), ("stub", False, NUMBERED_SYSCALL), *END]), "table", 16
    for name, start in (("returning", RETURNING_START), ("calling", CALLING_START)):
        yield name + "-start", module([("entry", True, lea("table")), ("table", False, table(0x1000, start)), *END]), "table", 16
    yield "branched-start", module([("entry", True, lea("table")), ("jump", True, call("table")),
                                    ("table", False, table(0x1000, DECODABLE_START)), *END]), "table", 16


def converted_code():
    for place, following in (("before-function", END), ("last-gap", ())):
        yield "lowered-stub-after-table-" + place, stub(LOWERED, TABLE_BEFORE, following)
    yield "lowered-stub-into-function", stub(EXTRQ + b"\x90" * 10, TABLE_BEFORE, END)


def intel_flags(target, flags):
    return [*flags, "--to-rosetta" if target == "macos" else "--to-intel"]


def main():
    relinker = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory(prefix="anyps5-code-segment-tables-") as directory:
        work = Path(directory)
        failures = []

        def check(runner, name, *arguments):
            try:
                return runner(relinker, work, name, *arguments)
            except AssertionError as error:
                failures.append((name, error))
                return None

        for target, flags in TARGETS:
            for name, (image, labels) in ACCEPTED:
                content = image[labels["table"]:labels["routine"]]
                for mode, mode_flags in (("", flags), ("-to-intel", intel_flags(target, flags))):
                    for prefix, runner in (("", run), ("module-", run_module)):
                        case = f"{prefix}{name}-{target}{mode}"
                        output = check(runner, case, image, mode_flags)
                        if output is None:
                            continue
                        found = output.find(content)
                        if found < 0:
                            failures.append((case, "table changed"))
                        elif (output[found + len(content):found + len(content) + len(EXTRQ)] == EXTRQ) != (mode == ""):
                            failures.append((case, "code after the table"))
            for name, (image, labels), label, offset in refused():
                error = FORBIDDEN % (labels[label] + offset)
                check(run, f"{name}-{target}", image, flags, error)
                check(run_module, f"module-{name}-{target}", image, flags, error)
            for name, (image, labels) in converted_code():
                output = check(run, f"{name}-{target}", image, intel_flags(target, flags))
                content = image[labels["table"]:labels["stub"]]
                found = -1 if output is None else output.find(content)
                if found >= 0 and output[found + len(content):found + len(content) + len(EXTRQ)] == EXTRQ:
                    failures.append((name, "stub was not converted"))
        for name, error in failures:
            print(name, error)
        assert not failures, len(failures)
    print("Code segment table tests passed")


if __name__ == "__main__":
    main()
