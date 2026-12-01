import sys, os, json
from multiprocessing import Pool

BINDINGS = sys.argv[1]
SRC = sys.argv[2]
OUT = sys.argv[3]
EXTRA = json.loads(sys.argv[4])
LISTFILE = sys.argv[5]
JOBS = int(sys.argv[6]) if len(sys.argv) > 6 else 2

sys.path.insert(0, BINDINGS)
import clang.cindex as ci

ci.Config.set_library_file("/usr/lib/llvm-18/lib/libclang-18.so.1")

K = ci.CursorKind
FUNC_KINDS = {K.FUNCTION_DECL, K.CXX_METHOD, K.CONSTRUCTOR, K.DESTRUCTOR, K.CONVERSION_FUNCTION}
DESCEND = {K.NAMESPACE, K.CLASS_DECL, K.STRUCT_DECL, K.UNION_DECL, K.LINKAGE_SPEC, K.UNEXPOSED_DECL}
SKIP_FILE_PREFIXES = tuple(p for p in EXTRA.get("skip_prefixes", []))


def qual(c):
    parts = []
    p = c
    while p is not None and p.kind != K.TRANSLATION_UNIT:
        parts.append(p.spelling or "(anon)")
        p = p.semantic_parent
    return "::".join(reversed(parts))


def class_path(c):
    parts = []
    p = c
    while p is not None and p.kind != K.TRANSLATION_UNIT:
        if p.kind == K.LINKAGE_SPEC:
            p = p.semantic_parent
            continue
        s = p.spelling
        if not s or "<" in s:
            return None
        if p.kind == K.NAMESPACE and p.is_anonymous():
            return None
        parts.append(s)
        p = p.semantic_parent
    return list(reversed(parts))


def nested(parts):
    if len(parts) == 1:
        return f"{len(parts[0])}{parts[0]}"
    return "N" + "".join(f"{len(x)}{x}" for x in parts) + "E"


def walk(c, out, seen):
    for ch in c.get_children():
        loc = ch.location
        f = loc.file.name if loc.file else ""
        if f and f.startswith(SKIP_FILE_PREFIXES):
            continue
        k = ch.kind
        if k == K.NAMESPACE:
            if ch.spelling in ("std", "__gnu_cxx", "__cxxabiv1") or ch.is_anonymous():
                continue
            walk(ch, out, seen)
            continue
        if k in (K.LINKAGE_SPEC, K.UNEXPOSED_DECL):
            walk(ch, out, seen)
            continue
        if k in (K.CLASS_DECL, K.STRUCT_DECL, K.UNION_DECL):
            if ch.is_definition():
                key = ch.get_usr()
                if key in seen:
                    continue
                seen.add(key)
                cp = class_path(ch)
                if cp:
                    out.append(("CLASS", nested(cp), qual(ch), f))
                walk(ch, out, seen)
            continue
        if k in FUNC_KINDS:
            m = ch.mangled_name
            if m:
                virt = "V" if (k == K.CXX_METHOD or k == K.DESTRUCTOR) and ch.is_virtual_method() else ""
                pure = "P" if k == K.CXX_METHOD and ch.is_pure_virtual_method() else ""
                out.append((k.name + virt + pure, m, qual(ch) + "(" + ",".join(a.type.spelling for a in ch.get_arguments()) + ")", f))
            continue
        if k == K.VAR_DECL:
            m = ch.mangled_name
            if m:
                out.append(("VAR", m, qual(ch), f))
            continue


def parse_batch(batch):
    name, headers = batch
    idx = ci.Index.create()
    text = "".join(f'#include "{h}"\n' for h in headers) + EXTRA.get("tail", "")
    fn = os.path.join(SRC, "__harvest_" + name.replace("/", "_") + ".cc")
    try:
        tu = idx.parse(fn, args=EXTRA["args"], unsaved_files=[(fn, text)],
                       options=0x200 | 0x40 | 0x01)
    except Exception as e:
        return name, [], [str(e)]
    errs = [str(d) for d in tu.diagnostics if d.severity >= 3][:20]
    out = []
    walk(tu.cursor, out, set())
    return name, out, errs


def main():
    headers = [l.strip() for l in open(LISTFILE) if l.strip()]
    groups = {}
    for h in headers:
        groups.setdefault(os.path.dirname(h), []).append(h)
    batches = []
    for d, hs in sorted(groups.items()):
        for i in range(0, len(hs), 40):
            batches.append((f"{d}#{i}", hs[i:i + 40]))
    total = 0
    with open(OUT, "w") as fo, open(OUT + ".err", "w") as fe, Pool(JOBS) as pool:
        for name, out, errs in pool.imap_unordered(parse_batch, batches):
            for row in out:
                fo.write("\t".join(row) + "\n")
            total += len(out)
            fe.write(f"== {name} {len(out)}\n" + "".join(e + "\n" for e in errs))
            fe.flush()
    print("batches", len(batches), "rows", total)


if __name__ == "__main__":
    main()
