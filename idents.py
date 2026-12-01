import sys, os, re
sys.path.insert(0, "/home/user/wt/chore-webrtc-name-unknown-exports/tools")
import nid_names
t = dict(l.split()[:2] for l in open(sys.argv[1]))
ids = set()
rx = re.compile(rb"[A-Za-z_][A-Za-z0-9_]{2,}")
for root in sys.argv[2:]:
    for dp, dn, fn in os.walk(root):
        if "/.git" in dp: continue
        for f in fn:
            if f.endswith((".h", ".cc", ".c", ".cpp", ".hpp", ".S", ".def", ".txt", ".gn", ".gni")):
                try:
                    ids.update(rx.findall(open(os.path.join(dp, f), "rb").read()))
                except Exception:
                    pass
print("idents", len(ids), file=sys.stderr)
for i in ids:
    s = i.decode()
    h = nid_names.compute_nid(s)
    if h in t: print(t[h], h, s)
