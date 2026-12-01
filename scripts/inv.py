import json, re, sys, subprocess
from pathlib import Path
from collections import Counter
root = Path(sys.argv[1]); prog = json.load(open(sys.argv[2]))['libraries']['groups'][0]
out = sys.argv[3]
base = root / "core/libs/prx/libSceNKWebKit"
todo = set(prog['todo_names'])
loc = {}
for f in sorted(base.rglob("*.cpp")):
    if "tests" in f.relative_to(base).parts: continue
    t = f.read_text(errors="replace")
    for m in re.finditer(r"APS5_VABI\s+([A-Za-z0-9_$]+)\s*\(", t):
        n = m.group(1)
        if n in todo and n not in loc:
            loc[n] = (str(f.relative_to(root)), t[:m.start()].count("\n") + 1)
names = sorted(todo)
raw = [re.sub(r"_nid_(postfix|no_patch|no_patch_cut)$", "", n) for n in names]
p = subprocess.run(["c++filt"], input="\n".join(raw), capture_output=True, text=True)
dem = p.stdout.splitlines()
rows = []
for n, r, d in zip(names, raw, dem):
    if "LegacyUnknown" in n:
        cls = "unknown"; grp = "unknown"
    elif r.startswith("_Z"):
        cls = "cpp"
        dd = re.sub(r"^(non-virtual thunk to |virtual thunk to |vtable for |typeinfo for |typeinfo name for |guard variable for |construction vtable for )", "", d)
        # strip return type for templates
        parts = re.split(r"::", re.sub(r"<[^<>]*(<[^<>]*(<[^<>]*>[^<>]*)*>[^<>]*)*>", "", dd.split("(")[0]))
        parts = [x.strip() for x in parts]
        if len(parts) >= 3: grp = parts[0] + "::" + parts[1]
        elif len(parts) == 2: grp = parts[0] + "::" + parts[1] if parts[0] in ("WTF","WebCore","JSC","WebKit","Inspector","bmalloc","PAL","Gigacage","Nicosia","WebCore::DisplayList") and False else parts[0] + "::(free)"
        else: grp = "(global)"
        if len(parts) >= 2 and parts[0] in ("WTF","WebCore","JSC","WebKit","Inspector","bmalloc","PAL","Gigacage") and len(parts)==2:
            grp = parts[0] + "::(free)"
    else:
        cls = "c"
        m = re.match(r"(WK[A-Z][a-z]+|JS[A-Z][a-z]+|[A-Za-z]+)", r)
        grp = "C:" + (m.group(1) if m else r)
    f, l = loc.get(n, ("?", 0))
    rows.append(dict(name=n, raw=r, dem=d, cls=cls, grp=grp, file=f, line=l))
json.dump(rows, open(out, "w"), indent=0)
print(Counter(r['cls'] for r in rows))
print(Counter(r['file'] for r in rows).most_common(10))
