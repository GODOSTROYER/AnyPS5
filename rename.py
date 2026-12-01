import sys, re, os
sys.path.insert(0, "/home/user/anyps5/tools")
import nid_names
hits_file, repo = sys.argv[1], sys.argv[2]
d = f"{repo}/core/libs/prx/libSceNKWebKit"
exp_p = f"{d}/Export.cpp"
hdrs = [f"{d}/include/InventoryExports.hpp", f"{d}/include/LegacyExports.hpp"]
src = open(exp_p).read()
hs = {h: open(h).read() for h in hdrs}
tokens = set(re.findall(r"\b_Z\w+", src + "".join(hs.values())))
for root, _, fs in os.walk(f"{repo}/core/libs"):
    for f in fs:
        if f.endswith((".cpp", ".hpp")) and os.path.join(root, f) not in [exp_p] + hdrs:
            tokens.update(re.findall(r"\b_Z\w+", open(os.path.join(root, f), errors="replace").read()))
done = []
for line in open(hits_file):
    u, nid, m = line.rstrip("\n").split("\t")[:3]
    assert nid_names.compute_nid(m) == nid, (m, nid)
    if m in tokens:
        print("skip existing", m, file=sys.stderr); continue
    block = f"int APS5_VABI {u}() {{\n    NotImplemented_nid_no_patch(__func__);\n}}\nAPS5_EXPORT(\"{nid}\", {u});\n"
    assert src.count(block) == 1, u
    src = src.replace(block, f"int APS5_VABI {m}() {{\n    NotImplemented_nid_no_patch(__func__);\n}}\n")
    decl = f"int APS5_VABI {u}();\n"
    n = 0
    for h in hdrs:
        c = hs[h].count(decl); n += c
        hs[h] = hs[h].replace(decl, f"int APS5_VABI {m}();\n")
    assert n == 1, u
    done.append((u, nid, m))
open(exp_p, "w").write(src)
for h in hdrs: open(h, "w").write(hs[h])
with open(hits_file + ".done", "w") as f:
    for r in done: f.write("\t".join(r) + "\n")
print("renamed", len(done))
