import sys, itertools, string
sys.path.insert(0, "/home/user/wt/chore-webrtc-name-unknown-exports/tools")
import nid_names
t = dict(l.split()[:2] for l in open("nid_targets.txt"))
bases = [("_ZN3rtc18NetworkManagerBase21GetAnyAddressNetworks", "Ev"),
         ("_ZNK3rtc18NetworkManagerBase11GetNetworks", "Ev"),
         ("_ZN6webrtc12AudioEncoder24ReclaimContainedEncoders", "Ev")]
words = ["sce_v2","__sce_v2","sce","v2","sce2","cxx11","cxx","sce_cxxvers","__sce","SCE","sce_v1","v1","prospero","ps5","orbis","dinkum","dk","ne180000","ne190000","ne200000","ne170000","ue170006"]
alpha = string.ascii_lowercase + string.digits + "_"
def gen():
    yield from words
    for n in range(1, 5):
        for c in itertools.product(alpha, repeat=n):
            yield "".join(c)
found = 0
for tag in gen():
    for b, s in bases:
        m = f"{b}B{len(tag)}{tag}{s}"
        h = nid_names.compute_nid(m)
        if h in t:
            print(t[h], h, m); found += 1
    if found >= 3: break
print("done", found)
