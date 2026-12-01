import subprocess,re,sys,json
br,base,hits,out=sys.argv[1:5]; prs=sys.argv[5:]
sym2nid={l.split()[1]+'_nid_postfix':l.split()[0] for l in open(hits)}
files=['core/libs/prx/libSceIcu/LegacyExports.cpp','core/libs/prx/libSceIcu/include/LegacyExports.hpp']
def run(c): return subprocess.run(c,capture_output=True,text=True,cwd='/home/user/anyps5').stdout
def blocks(a,b):
    t=run(['git','merge-tree','--write-tree',a,b]).split('\n')[0]
    bl=[]
    for f in files:
        bl+=re.findall(r'^<<<<<<<.*?^>>>>>>>[^\n]*',run(['git','show','%s:%s'%(t,f)]),flags=re.S|re.M)
    return bl
bad=set(); rep={}
for p in prs:
    b0=blocks(base,p); b1=blocks(br,p)
    s=set()
    for blk in b1:
        for x in re.findall(r'(_Z\w+?_nid_postfix)',blk):
            if x in sym2nid: s.add(sym2nid[x])
    rep[p]=(len(b0),len(b1),len(s)); bad|=s
    print(p,len(b0),len(b1),len(s),flush=True)
json.dump(sorted(bad),open(out,'w')); print('bad',len(bad))
