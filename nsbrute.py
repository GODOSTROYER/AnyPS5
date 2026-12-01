import sys, itertools, string
sys.path.insert(0, sys.argv[1])
import nid_names
t = dict(l.split()[:2] for l in open(sys.argv[2]))
names = [l.strip() for l in open(sys.argv[3])]
cands = ["__sce_v2","__sce_v1","__sce_v3","__sce","__2","__Cr","__ndk1","__u","__sce","__ps","__ps5","__orbis","__prospero","__h","__v1","__llvm","__std","_V1","__Sony","__sony","__p","__x","__y","__libcpp","__fx","__s","__S","__0","__3","__ps4"]
for a in string.ascii_letters + string.digits:
    cands.append("__" + a)
for a, b in itertools.product(string.ascii_letters, repeat=2):
    cands.append("__" + a + b)
hits = 0
for n in names:
    variants = set()
    for v in (n, n.replace("C2E", "C1E"), n.replace("D2E", "D1E")):
        variants.add(v)
    for v in variants:
        for c in cands:
            m = v.replace("St3__1", f"St{len(c)}{c}")
            h = nid_names.compute_nid(m)
            if h in t:
                print(t[h], h, m); hits += 1
print("hits", hits)
