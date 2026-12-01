import sys,re,subprocess,glob
sys.path.insert(0,'/home/user/anyps5/tools'); import nid_names as n
T=set(l.strip() for l in open(sys.argv[1]) if l.strip())
names=set()
for o in glob.glob(sys.argv[2]+'/*.o'):
    for l in subprocess.run(['/usr/lib/llvm-18/bin/llvm-nm','-j',o],capture_output=True,text=True).stdout.split():
        names.add(l)
def var(m):
    out={m}
    for x in re.finditer(r"(C[123]|D[012])(?=E)",m):
        for r in (["C1","C2"] if x.group(1)[0]=="C" else ["D0","D1","D2"]):
            out.add(m[:x.start()]+r+m[x.end():])
    return out
hits={}
for m in names:
    for v in var(m):
        h=n.compute_nid(v)
        if h in T and h not in hits: hits[h]=v
for h,v in sorted(hits.items(),key=lambda x:x[1]): print(h,v)
print(len(names),'names',len(hits),'hits',file=sys.stderr)
