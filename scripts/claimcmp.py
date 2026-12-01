import json, sys, re
from pathlib import Path
def load(p):
    try: return json.load(open(p))['libraries']['groups'][0]
    except Exception: return None
m = load(sys.argv[1]); W = Path(sys.argv[2]); N = sys.argv[3]
h, b = load(W/'h.json'), load(W/'b.json')
DEF = re.compile(r"\bAPS5_VABI\s+([A-Za-z0-9_$]+)\s*\(")
def bodies(root):
    out = {}
    base = root / "core/libs/prx" / sys.argv[4]
    if not base.exists(): return out
    for f in base.rglob("*.cpp"):
        if "tests" in f.relative_to(base).parts: continue
        t = f.read_text(errors="replace")
        for mm in DEF.finditer(t):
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
            out[mm.group(1)] = re.sub(r"\s+", " ", t[mm.start():j+1])
    return out
res = {"pr": int(N), "mb": (W/'mb').read_text().strip()}
if h is None:
    res["error"] = "head progress failed"; print(json.dumps(res)); sys.exit()
todo = set(m['todo_names'])
hd, ht = set(h['done_names']), set(h['todo_names'])
bd = set(b['done_names']) if b else set(); bt = set(b['todo_names']) if b else set()
hi = set(h.get('inert_names', []))
hb, bb = bodies(W/'h'), bodies(W/'b')
mb_ = bodies(Path('/home/user/AnyPS5'))
impl = sorted(n for n in todo if n in hd and n not in bd)
removed = sorted(n for n in todo if n not in hd and n not in ht and (n in bt or n in bb))
touched = sorted(n for n in todo if n in ht and ((n in bb and hb.get(n) != bb.get(n)) or (n not in bb and hb.get(n) != mb_.get(n))))
res.update(impl=impl, inert=sorted(set(impl) & hi), removed=removed, touched=touched,
           base_has=len(todo & (bt | bd)), base_todo=len(todo & bt), head_done=h['done'], head_todo=h['todo'], base_done=b['done'] if b else None)
print(json.dumps(res))
