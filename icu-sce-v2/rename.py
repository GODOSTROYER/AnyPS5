import re,sys,json
root,hits,excl=sys.argv[1],sys.argv[2],sys.argv[3]
ex=set(json.load(open(excl))) if excl!='-' else set()
m={}
for l in open(hits):
    p=l.split()
    if len(p)==2 and p[0] not in ex: m[p[0]]=p[1]
cpp=root+'/core/libs/prx/libSceIcu/LegacyExports.cpp'; hpp=root+'/core/libs/prx/libSceIcu/include/LegacyExports.hpp'
c=open(cpp).read(); h=open(hpp).read(); n=0
for nid,sym in m.items():
    e=re.search(r'APS5_EXPORT\("%s", *(sceIcuLegacyUnknown\w+_nid_no_patch)\);\n'%re.escape(nid),c)
    if not e: print('missing',nid); continue
    ph=e.group(1); new=sym+'_nid_postfix'
    assert new not in c and new not in h, new
    c=c.replace(e.group(0),'')
    assert c.count(ph)==1 and h.count(ph)==1, ph
    c=c.replace(ph,new); h=h.replace(ph,new); n+=1
open(cpp,'w').write(c); open(hpp,'w').write(h); print('renamed',n)
