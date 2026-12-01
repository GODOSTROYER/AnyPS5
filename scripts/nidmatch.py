import sys, re
sys.path.insert(0, '/home/user/AnyPS5/tools')
from nid_names import compute_nid
unk = dict(l.split() for l in open(sys.argv[1]))
syms = [l.split() for l in open(sys.argv[2])]
def strip68(s):
    s2 = s.replace('icu_68', 'icu_68')
    return s2
cands = {}
def add(name, tag):
    cands.setdefault(name, tag)
for lib, typ, s in syms:
    add(s, f'{lib}:{typ}')
    if re.search(r'_68$', s): add(s[:-3], f'{lib}:{typ}:strip68')
    if 'St7__cxx11' in s:
        add(s.replace('NSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEE', 'NSt3__112basic_stringIcNS_11char_traitsIcEENS_9allocatorIcEEEE').replace('St7__cxx11', 'St3__1'), f'{lib}:{typ}:libc++')
    if 'w' in s and s.startswith('_Z'):
        pass
hits = {}
for name, tag in cands.items():
    n = compute_nid(name)
    if n in unk: hits[n] = (name, tag)
print(len(cands), 'candidates', len(hits), 'hits of', len(unk))
for n, (name, tag) in sorted(hits.items(), key=lambda x: x[1]):
    print(n, tag, name)
