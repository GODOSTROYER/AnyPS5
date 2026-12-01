import sys, re
sys.path.insert(0, "/home/user/anyps5/tools")
import nid_names
S = sys.argv[1]; files = sys.argv[2:]
targets = {}
for l in open(S + "/unknown.txt"):
    n, nid = l.split(); targets[nid] = n
hits = {}; seen = set()
def chk(x, why):
    if x in seen: return
    seen.add(x)
    h = nid_names.compute_nid(x)
    if h in targets and h not in hits: hits[h] = (x, why)
def variants(m):
    out = {m}
    for x in re.finditer(r"(C[123]|D[012])(?=E)", m):
        for r in (["C1", "C2"] if x.group(1)[0] == "C" else ["D0", "D1", "D2"]):
            out.add(m[:x.start()] + r + m[x.end():])
    return out
for f in files:
    for line in open(f, errors="replace"):
        p = line.rstrip("\n").split("\t")
        if len(p) < 3: continue
        kind, m, q = p[0], p[1], p[2]
        if kind == "CLASS":
            for pre in ("_ZTV", "_ZTI", "_ZTS"): chk(pre + m, q)
            inner = m[1:-1] if m.startswith("N") else m
            for suf in ("C1Ev","C2Ev","D0Ev","D1Ev","D2Ev","C1ERKS_","C2ERKS_","C1EOS_","C2EOS_","aSERKS_","aSEOS_"):
                chk("_ZN" + inner + suf + "" if m.startswith("N") else "_Z" + m + suf, q + " implicit")
                if m.startswith("N"): chk("_ZN" + inner + suf, q + " implicit")
            continue
        for v in variants(m):
            chk(v, q)
            if kind.endswith("V") and v.startswith("_ZN"):
                body = v[2:]
                for off in range(8, 1040, 8): chk(f"_ZThn{off}_" + body, "thunk " + q)
                for off in range(8, 400, 8): chk(f"_ZTv0_n{off}_" + body, "vthunk " + q)
for h, (x, w) in sorted(hits.items(), key=lambda t: targets[t[0]]):
    print(targets[h], h, x, w, sep="\t")
print("checked", len(seen), "hits", len(hits), file=sys.stderr)
