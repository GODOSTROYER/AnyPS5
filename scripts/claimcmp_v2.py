import json, sys, re, os
from pathlib import Path
LIB = "libSceNKWebKit"
D = Path(sys.argv[1]); prog = sys.argv[2]
def load(p):
    try: return json.load(open(p))['libraries']['groups'][0]
    except Exception: return None
m = load(prog); todo = set(m['todo_names'])
DEF = re.compile(r"\bAPS5_VABI\s+([A-Za-z0-9_$]+)\s*\(")
STUB = re.compile(r"^\{\s*NotImplemented_nid_no_patch\(__func__\);\s*\}$")
def bodies(root):
    out = {}
    base = root / "t/core/libs/prx" / LIB
    if not base.exists(): return out
    for f in base.rglob("*.cpp"):
        if "tests" in f.relative_to(base).parts: continue
        t = f.read_text(errors="replace")
        for mm in DEF.finditer(t):
            n = mm.group(1)
            if n not in todo: continue
            i = t.find("{", mm.end()); semi = t.find(";", mm.end())
            if i < 0 or (0 <= semi < i): continue
            d = 0; j = i
            while j < len(t):
                c = t[j]
                if c == "{": d += 1
                elif c == "}":
                    d -= 1
                    if d == 0: break
                j += 1
            body = re.sub(r"\s+", " ", t[i:j+1]).strip()
            out[n] = (str(f.relative_to(base)), body)
    return out
bcache = {}
mbt = dict(l.split() for l in open(D/'nk_bt.txt'))
for l in open(D/'nk_mb.txt'):
    N, H, MB = l.split()
    hdir = D/'pr'/N; bt = mbt.get(N)
    bdir = D/'tcache'/bt if bt else None
    h = load(hdir/'p.json'); b = load(bdir/'p.json') if bdir else None
    res = {"pr": int(N), "mb": MB}
    if h is None:
        res["error"] = "head progress failed"; print(json.dumps(res)); continue
    hd, ht = set(h['done_names']), set(h['todo_names'])
    bd = set(b['done_names']) if b else set(); bt_ = set(b['todo_names']) if b else set()
    hb = bodies(hdir)
    if bt not in bcache: bcache[bt] = bodies(bdir) if bdir else {}
    bb = bcache[bt]
    impl = sorted(n for n in todo if n in hd and n not in bd)
    removed = sorted(n for n in todo if n not in hd and n not in ht and n in bt_)
    touched = []; moved = []
    for n in todo & ht:
        hv = hb.get(n); bv = bb.get(n)
        if hv is None: continue
        if STUB.match(hv[1]):
            if bv is not None and bv[0] != hv[0] and (main_file := None) is None:
                moved.append(n)
            continue
        if bv is None or bv[1] != hv[1]:
            touched.append(n)
    res.update(impl=impl, removed=removed, touched=sorted(touched), moved=sorted(moved),
               base_has=len(todo & (bt_ | bd)), head_done=h['done'], head_todo=h['todo'], base_done=b['done'] if b else None)
    print(json.dumps(res))
