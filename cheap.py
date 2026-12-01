import sys, re
sys.path.insert(0, "/home/user/anyps5/tools")
import nid_names
S = sys.argv[1]
targets = {}
for l in open(S + "/unknown.txt"):
    n, nid = l.split()
    targets[nid] = n
known = [l.strip() for l in open(S + "/known.txt") if l.strip()]
hits = {}
def chk(x, why):
    h = nid_names.compute_nid(x)
    if h in targets and h not in hits:
        hits[h] = (x, why)
def parse_name(s, i):
    j = i
    while s[j].isdigit(): j += 1
    n = int(s[i:j]); return s[j:j+n], j+n
classes = set()
for k in known:
    m = re.match(r"_ZNK?((?:\d+[A-Za-z_][A-Za-z0-9_]*)+)", k)
    if m:
        body = m.group(1); comps = []; i = 0
        while i < len(body) and body[i].isdigit():
            c, i = parse_name(body, i); comps.append(c)
        for n in range(1, len(comps)):
            classes.add(tuple(comps[:n]))
    for a in ("C1", "C2", "C3", "D0", "D1", "D2"):
        for b in ("C1", "C2", "C3", "D0", "D1", "D2"):
            if a[0] == b[0] and a != b:
                for mm in re.finditer(a + "E", k):
                    chk(k[:mm.start()] + b + k[mm.end():], "variant " + k)
    if k.startswith("_ZN"):
        body = k[2:]
        for off in range(8, 1040, 8):
            chk(f"_ZThn{off}_" + body, "thunk " + k)
        for off in range(8, 400, 8):
            chk(f"_ZTv0_n{off}_" + body, "vthunk " + k)
    if k.startswith("_ZTh") or k.startswith("_ZTv"):
        m2 = re.match(r"_ZT(?:hn\d+|v0_n\d+)_(.*)", k)
        if m2: chk("_Z" + m2.group(1), "unthunk " + k)
for c in classes:
    enc = ("N" + "".join(f"{len(x)}{x}" for x in c) + "E") if len(c) > 1 else f"{len(c[0])}{c[0]}"
    for p in ("_ZTV", "_ZTI", "_ZTS"):
        chk(p + enc, "class")
    inner = enc[1:-1] if len(c) > 1 else enc
    for suf in ("C1Ev","C2Ev","D0Ev","D1Ev","D2Ev","C1ERKS_","C2ERKS_","C1EOS_","C2EOS_","aSERKS_","aSEOS_"):
        chk("_ZN" + inner + suf if len(c) > 1 else "_ZN" + enc + suf, "implicit")
for h, (x, w) in sorted(hits.items(), key=lambda t: targets[t[0]]):
    print(targets[h], h, x, w, sep="\t")
print("classes", len(classes), "hits", len(hits), file=sys.stderr)
