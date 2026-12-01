import os, re, sys, json, collections
from pathlib import Path
D = Path(sys.argv[1]); MAIN = Path(sys.argv[2])
names = set(open(D/'unclaimed_names.txt').read().split())
TOK = re.compile(r"[A-Za-z_$][A-Za-z0-9_$]*")
def scan(root):
    cnt = collections.Counter()
    for dp, dn, fn in os.walk(root):
        for f in fn:
            if not f.endswith(('.cpp', '.hpp', '.h', '.txt', '.md')): continue
            p = os.path.join(dp, f)
            rel = os.path.relpath(p, root)
            try: t = open(p, errors='replace').read()
            except Exception: continue
            for m in TOK.findall(t):
                if m in names: cnt[(m, rel)] += 1
    return cnt
bt = dict(l.split() for l in open(D/'nk_bt.txt'))
bcache = {}
out = collections.defaultdict(list)
for l in open(D/'nk_mb.txt'):
    n = l.split()[0]
    root = D/'pr'/n/'t/core/libs/prx/libSceNKWebKit'
    if not root.exists(): continue
    c = scan(root)
    b = bt[n]
    if b not in bcache:
        br = D/'tcache'/b/'t/core/libs/prx/libSceNKWebKit'
        bcache[b] = scan(br) if br.exists() else collections.Counter()
    base = bcache[b]
    for (name, rel), v in c.items():
        if v != base.get((name, rel), 0):
            out[name].append((int(n), rel))
json.dump(out, open(D/'mentions.json', 'w'))
print(len(out))
