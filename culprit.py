import subprocess, re, sys
S = sys.argv[1]
ren = [l.rstrip("\n").split("\t") for l in open(f"{S}/work/ren.tsv")]
prs = [l.split()[0] for l in open(f"{S}/work/conf.txt") if int(l.split()[2]) > int(l.split()[1])]
files = ["core/libs/prx/libSceNKWebKit/Export.cpp", "core/libs/prx/libSceNKWebKit/include/InventoryExports.hpp", "core/libs/prx/libSceNKWebKit/include/LegacyExports.hpp"]
def g(*a): return subprocess.run(["git", *a], capture_output=True, text=True).stdout
bad = {}
for n in prs:
    r = f"refs/upr/{n}"
    mb = g("merge-base", r, "upstream/main").strip()
    for f in files:
        base = g("show", f"{mb}:{f}").split("\n")
        hunks = []
        for m in re.finditer(r"^@@ -(\d+)(?:,(\d+))?", g("diff", "-U0", mb, r, "--", f), re.M):
            s = int(m.group(1)); c = int(m.group(2) or 1)
            hunks.append((s - 2, s + max(c, 1) + 2))
        if not hunks: continue
        for u, nid, mg in ren:
            for i, line in enumerate(base, 1):
                if u in line:
                    lo, hi = (i - 1, i + 3) if f.endswith(".cpp") else (i, i)
                    if any(a <= hi and lo <= b for a, b in hunks):
                        bad.setdefault(u, set()).add(n)
for u, s in sorted(bad.items()): print(u, ",".join(sorted(s)))
print(len(bad), file=sys.stderr)
