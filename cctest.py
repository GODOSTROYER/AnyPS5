import sys, json
sys.path.insert(0, sys.argv[1])
import clang.cindex as ci
ci.Config.set_library_file("/usr/lib/llvm-18/lib/libclang-18.so.1")
args = json.load(open(sys.argv[3]))["args"]
idx = ci.Index.create()
tu = idx.parse(sys.argv[2], args=args, options=0x200 | 0x40)
def walk(c, d=0):
    for ch in c.get_children():
        f = ch.location.file.name if ch.location.file else ""
        if "/usr/" in f or "libcxx" in f: continue
        if "PushResampler" in (ch.spelling or "") or d>0:
            print("  "*d, ch.kind.name, ch.spelling, ch.mangled_name if ch.kind.name in ("CXX_METHOD","CONSTRUCTOR","DESTRUCTOR","FUNCTION_DECL") else "")
        if ch.kind.name in ("NAMESPACE","CLASS_DECL","STRUCT_DECL","CLASS_TEMPLATE") and d < 3:
            walk(ch, d+1 if "PushResampler" in (ch.spelling or "") or d>0 else d)
walk(tu.cursor)
