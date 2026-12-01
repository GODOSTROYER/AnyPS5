import json, sys, collections, re
sys.path.insert(0, sys.argv[1])
from classify import classify, core
D = sys.argv[1]
rows = json.load(open(f'{D}/stubs_main.json'))
claims = [json.loads(l) for l in open(f'{D}/claims_v2.jsonl')]
claimed = collections.defaultdict(set); touched = collections.defaultdict(set)
errs = [c['pr'] for c in claims if 'error' in c]
for c in claims:
    if 'error' in c: continue
    for k in ('impl', 'removed', 'touched'):
        for n in c.get(k, []): claimed[n].add(c['pr'])
    for n in c.get('moved', []): touched[n].add(c['pr'])
def klass(r):
    d = core(r['dem'])
    s = re.sub(r"<[^<>]*(<[^<>]*(<[^<>]*>[^<>]*)*>[^<>]*)*>", "", d.split("(")[0])
    p = s.split("::")
    return "::".join(p[:-1]) if len(p) > 1 else p[0]
for r in rows:
    r['g'], r['k'] = classify(r)
    r['klass'] = klass(r) if r['cls'] == 'cpp' else r['grp']
    r['claimed'] = sorted(claimed.get(r['name'], []))
    r['moved'] = sorted(touched.get(r['name'], []))
    r['partial'] = not r['file'].endswith('Export.cpp')
json.dump(rows, open(f'{D}/stubs_full.json', 'w'))
G = collections.OrderedDict()
for r in sorted(rows, key=lambda r: r['g']):
    G.setdefault((r['g'], r['k']), []).append(r)
print("errors", errs)
tot = collections.Counter()
for (g, k), rs in G.items():
    n = len(rs); cl = sum(1 for r in rs if r['claimed']); pa = sum(1 for r in rs if r['partial'] and not r['claimed'])
    un = [r for r in rs if not r['claimed'] and not r['partial']]
    kc = collections.defaultdict(lambda: [0, 0])
    for r in rs:
        kc[r['klass']][0 if r['claimed'] else 1] += 1
    clean = sum(v[1] for kk, v in kc.items() if v[0] == 0 and not False)
    print(f"{n:5} claimed={cl:5} partial_unclaimed={pa:3} unclaimed={len(un):5} in_unclaimed_classes={clean:5} [{k}] {g}")
    tot['n'] += n; tot['cl'] += cl; tot['un'] += len(un)
print(tot, 'claimed names total', len(claimed), 'prs claiming', len({p for v in claimed.values() for p in v}))
