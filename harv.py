import sys, os, re, json
from multiprocessing import Pool
S, rev, listname, out, flags = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4], sys.argv[5]
JOBS = int(sys.argv[6]) if len(sys.argv) > 6 else 3
import clang.cindex as ci
ci.Config.set_library_file("/usr/lib/llvm-18/lib/libclang-18.so.1")
root = f"{S}/{rev}/Source"; W = f"{S}/work/{rev}-gen"
K = ci.CursorKind
FUNC = {K.FUNCTION_DECL, K.CXX_METHOD, K.CONSTRUCTOR, K.DESTRUCTOR, K.CONVERSION_FUNCTION}
cfg = f"{root}/WebCore/config.h" if listname in ("wc", "wk") else f"{root}/JavaScriptCore/config.h"
ARGS = ["-x", "c++", "-std=" + os.environ.get("CXXSTD", "c++17"), "-nostdinc++", "-isystem", f"{S}/work/cxx", "-isystem", "/usr/lib/llvm-18/include/c++/v1",
        "-U__linux__", "-U__linux", "-Ulinux", "-U__gnu_linux__", "-D__FreeBSD__=12",
        "-DWTF_PLATFORM_PLAYSTATION=1", "-DBPLATFORM_PLAYSTATION=1", "-DHAVE_CONFIG_H=1", "-DBUILDING_WITH_CMAKE=1",
        "-include", f"{W}/{flags}.h", "-include", cfg,
        "-I", f"{W}/stubs2", "-I", W, "-I", f"{W}/fwd", "-I", f"{root}/WTF", "-I", f"{root}/WTF/icu", "-I", f"{root}/bmalloc", "-I", f"{root}/WebCore/PAL",
        "-I", f"{W}/flatWC" if listname in ("wc", "wk") else f"{W}/flatJSC", "-I", f"{W}/flatJSC", "-I", f"{W}/flatWC",
        "-I", f"{root}/JavaScriptCore", "-I", f"{root}/WebCore", "-I", root, "-Wno-everything", "-ferror-limit=0", "-fno-spell-checking"]
NF = re.compile(r"'([^']+)' file not found")
def qual(c):
    parts = []; p = c
    while p is not None and p.kind != K.TRANSLATION_UNIT:
        parts.append(p.spelling or "(anon)"); p = p.semantic_parent
    return "::".join(reversed(parts))
def class_path(c):
    parts = []; p = c
    while p is not None and p.kind != K.TRANSLATION_UNIT:
        if p.kind in (K.LINKAGE_SPEC, K.UNEXPOSED_DECL): p = p.semantic_parent; continue
        s = p.spelling
        if not s or "<" in s or (p.kind == K.NAMESPACE and p.is_anonymous()): return None
        if p.kind == K.NAMESPACE and s in ("WTF", "JSC", "WebCore", "Inspector", "PAL", "bmalloc", "Gigacage", "WebKit") and False: pass
        parts.append(s); p = p.semantic_parent
    return list(reversed(parts))
def nested(parts):
    return f"{len(parts[0])}{parts[0]}" if len(parts) == 1 else "N" + "".join(f"{len(x)}{x}" for x in parts) + "E"
def walk(c, out, seen):
    for ch in c.get_children():
        f = ch.location.file.name if ch.location.file else ""
        if f.startswith("/usr/") or f.startswith(f"{S}/work/cxx"): continue
        k = ch.kind
        if k == K.NAMESPACE:
            if ch.spelling in ("std",) or ch.is_anonymous(): continue
            walk(ch, out, seen); continue
        if k in (K.LINKAGE_SPEC, K.UNEXPOSED_DECL): walk(ch, out, seen); continue
        if k in (K.CLASS_DECL, K.STRUCT_DECL, K.UNION_DECL):
            if ch.is_definition():
                key = ch.get_usr()
                if key in seen: continue
                seen.add(key); cp = class_path(ch)
                if cp: out.append(("CLASS", nested(cp), qual(ch), f))
                walk(ch, out, seen)
            continue
        if k in FUNC:
            m = ch.mangled_name
            if m:
                virt = "V" if k in (K.CXX_METHOD, K.DESTRUCTOR) and ch.is_virtual_method() else ""
                out.append((k.name + virt, m, qual(ch), f))
            continue
        if k == K.VAR_DECL:
            m = ch.mangled_name
            if m: out.append(("VAR", m, qual(ch), f))
def parse(batch):
    name, hs = batch
    text = "".join(f'#include "{h}"\n' for h in hs)
    fn = f"{W}/__h_{name}.cpp"
    idx = ci.Index.create()
    for attempt in range(12):
        tu = idx.parse(fn, args=ARGS, unsaved_files=[(fn, text)], options=0x01 | 0x40 | 0x200)
        missing = set()
        for d in tu.diagnostics:
            m = NF.search(d.spelling)
            if m and d.severity >= 3: missing.add(m.group(1))
        if not missing: break
        for mname in missing:
            p = os.path.join(W, "stubs2", mname)
            os.makedirs(os.path.dirname(p), exist_ok=True)
            if not os.path.exists(p): open(p, "w").close()
    errs = [str(d) for d in tu.diagnostics if d.severity >= 3]
    out = []; walk(tu.cursor, out, set())
    return name, out, len(errs), errs[:8]
if __name__ == "__main__":
    hs = [l.strip() for l in open(f"{W}/{listname}.list") if l.strip()]
    groups = {}
    for h in hs: groups.setdefault(os.path.dirname(h), []).append(h)
    batches = []
    for d, g in sorted(groups.items()):
        for i in range(0, len(g), 30):
            batches.append((re.sub(r"[^A-Za-z0-9]", "_", os.path.relpath(d, root)) + f"_{i}", g[i:i+30]))
    if len(sys.argv) > 7: batches = batches[:int(sys.argv[7])]
    total = 0
    with open(out, "w") as fo, open(out + ".err", "w") as fe, Pool(JOBS) as pool:
        for name, rows, ne, errs in pool.imap_unordered(parse, batches):
            for r in rows: fo.write("\t".join(r) + "\n")
            total += len(rows)
            fe.write(f"== {name} rows={len(rows)} errs={ne}\n" + "".join(e + "\n" for e in errs)); fe.flush()
    print(listname, "batches", len(batches), "rows", total)
