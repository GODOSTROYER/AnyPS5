import sys, re, hashlib
from base64 import b64encode

TOOLS = sys.argv[1]
TARGETS = sys.argv[2]
FILES = sys.argv[3:]

sys.path.insert(0, TOOLS)
import nid_names

targets = {}
for l in open(TARGETS):
    p = l.split()
    if len(p) >= 2:
        targets[p[0]] = p[1]

CTOR = re.compile(r"C[123]E")
DTOR = re.compile(r"D[012]E")


def ctor_dtor_variants(m):
    out = {m}
    for mm in list(out):
        for x in re.finditer(r"(C[123]|D[012])(?=E)", mm):
            for r in (["C1", "C2"] if x.group(1)[0] == "C" else ["D0", "D1", "D2"]):
                out.add(mm[:x.start()] + r + mm[x.end():])
    return out


def ns_variants(m):
    yield m
    for a, b in (("3rtc", "6webrtc"), ("6webrtc", "3rtc"), ("7cricket", "6webrtc"), ("6webrtc", "7cricket")):
        for pre in ("_ZN", "_ZNK", "_ZTV", "_ZTI", "_ZTS", "_ZTVN", "_ZTIN", "_ZTSN", "_Z"):
            if m.startswith(pre + a):
                yield pre + b + m[len(pre) + len(a):]


hits = {}
count = 0


def check(name, origin):
    global count
    count += 1
    h = nid_names.compute_nid(name)
    if h in targets and h not in hits:
        hits[h] = (name, origin)


for f in FILES:
    for line in open(f, errors="replace"):
        parts = line.rstrip("\n").split("\t")
        if len(parts) < 3:
            continue
        kind, m, q = parts[0], parts[1], parts[2]
        if kind == "CLASS":
            nn = m
            base = nn if nn.startswith("N") else nn
            for pre in ("_ZTV", "_ZTI", "_ZTS"):
                check(pre + nn, q)
            inner = nn[1:-1] if nn.startswith("N") else nn
            for suf in ("C1Ev", "C2Ev", "D0Ev", "D1Ev", "D2Ev", "C1ERKS_", "C2ERKS_", "C1EOS_", "C2EOS_", "aSERKS_", "aSEOS_"):
                check("_ZN" + inner + suf, q + " implicit")
            continue
        for v0 in ns_variants(m):
            for v in ctor_dtor_variants(v0):
                check(v, q)
                if "V" in kind[-2:] or kind.endswith("VP") or kind.endswith("V"):
                    body = v[2:]
                    for off in range(8, 520, 8):
                        check(f"_ZThn{off}_" + body, "thunk " + q)
                    for off in range(8, 200, 8):
                        check(f"_ZTv0_n{off}_" + body, "vthunk " + q)

for h, (n, q) in sorted(hits.items(), key=lambda x: targets[x[0]]):
    print(targets[h], h, n, q, sep="\t")
print("checked", count, "hits", len(hits), file=sys.stderr)
