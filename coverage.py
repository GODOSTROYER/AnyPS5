import sys, re
names = [l.split()[0] for l in open(sys.argv[1]) if not l.startswith("libwebrtcUnknown")]
have = set()
for f in sys.argv[2:]:
    for l in open(f, errors="replace"):
        p = l.rstrip("\n").split("\t")
        if len(p) < 2: continue
        m = p[1]
        if p[0] == "CLASS":
            inner = m[1:-1] if m.startswith("N") else m
            for suf in ("C1Ev","C2Ev","D0Ev","D1Ev","D2Ev","C1ERKS_","C2ERKS_","C1EOS_","C2EOS_","aSERKS_","aSEOS_"):
                have.add("_ZN"+inner+suf)
            continue
        have.add(m)
        for a,b in (("C2E","C1E"),("C1E","C2E"),("D2E","D1E"),("D1E","D2E"),("D0E","D1E"),("D1E","D0E")):
            have.add(m.replace(a,b))
miss = [n for n in names if n not in have and not n.startswith("_ZThn")]
print("named", len(names), "missing", len(miss))
for n in miss: print(n)
