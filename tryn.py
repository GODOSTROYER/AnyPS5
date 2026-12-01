import sys
sys.path.insert(0, "/home/user/wt/chore-webrtc-name-unknown-exports/tools")
import nid_names
t = dict(l.split()[:2] for l in open("nid_targets.txt"))
for n in sys.stdin:
    n = n.strip()
    if not n: continue
    h = nid_names.compute_nid(n)
    print(h, t.get(h, "-"), n)
