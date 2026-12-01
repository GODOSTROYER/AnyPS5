import json, re, collections, sys
D = sys.argv[1]
rows = json.load(open(f'{D}/stubs_full.json'))
ment = json.load(open(f'{D}/mentions.json'))
for r in rows:
    m = sorted({p for p, _ in ment.get(r['name'], []) if p != 13486} | set(r['moved']))
    r['mention'] = m
byk = collections.defaultdict(list)
for r in rows: byk[r['klass']].append(r)
kclaim = {k: sorted({p for r in v for p in r['claimed']}) for k, v in byk.items()}
def K(*ks): return lambda r: r['klass'] in ks
def N(*names): return lambda r: core_name(r) in names
def core_name(r):
    return re.sub(r"\(.*", "", r['dem'])
avail = lambda r: not r['claimed'] and not r['partial']
CHUNKS = [
 ("K1 WTF ICU collation + text break iterators + JSC CachePayload", "B (layouts from local WTF/JSC source)",
  lambda r: avail(r) and (r['klass'] in ('WTF::Collator', 'WTF::NonSharedCharacterBreakIterator', 'WTF::TextBreakIteratorCache', 'JSC::CachePayload') or core_name(r) in ('WTF::createIterator', 'WTF::wordBreakIterator', 'WTF::sentenceBreakIterator', 'WTF::isWordTextBreak'))),
 ("K2 WebCore value-object leftovers (Gradient, Pattern, PutImageData item, GraphicsLayerTransform, HitTestLocation, Animation, KeyframeValueList, PasteboardImage, SecurityOrigin, MIMETypeRegistry lists)", "B (layouts from pinned WebCore source; WebCore blobs not in local copy)",
  lambda r: avail(r) and (r['klass'] in ('WebCore::Gradient', 'WebCore::Pattern', 'WebCore::DisplayList::PutImageData', 'WebCore::GraphicsLayerTransform', 'WebCore::HitTestLocation', 'WebCore::Animation', 'WebCore::KeyframeValueList', 'WebCore::PasteboardImage', 'WebCore::SecurityOrigin', 'WebCore::MIMETypeRegistry'))),
 ("F1 (after #23056) AuthenticationChallenge/Base lifecycle + ResourceResponseBase::syntheticRedirectResponse", "B, blocked: copies ResourceResponse whose ctor/copy/dtor #23056 claims",
  lambda r: avail(r) and (r['klass'] in ('WebCore::AuthenticationChallenge', 'WebCore::AuthenticationChallengeBase') or core_name(r) == 'WebCore::ResourceResponseBase::syntheticRedirectResponse')),
 ("F2 (after #23084) TextResourceDecoder + built-in encodings + URL unescape", "B, blocked: needs the TextEncoding model #23084 claims",
  lambda r: avail(r) and (r['klass'] == 'WebCore::TextResourceDecoder' or core_name(r) in ('WebCore::UTF8Encoding', 'WebCore::WindowsLatin1Encoding', 'WebCore::newTextCodec', 'WebCore::decodeURLEscapeSequences'))),
 ("X  Leave to claimant: unclaimed members of classes an open PR is modelling", "conflict",
  lambda r: avail(r) and r['k'] in ('A', 'B') and r['klass'] not in ('WebCore', 'WTF', 'JSC') and kclaim.get(r['klass'])),
 ("X2 Not chunked: other A/B free functions (depend on claimed models, engine state or generated tables)", "mixed",
  lambda r: avail(r) and r['k'] in ('A', 'B')),
 ("S1 Foundation: WebCore::Settings generated layout (Settings, SettingsBase, inspector Settings, WKBundleSet* preferences)", "B-foundation",
  lambda r: avail(r) and (r['klass'] in ('WebCore::Settings', 'WebCore::InspectorFrontendClientLocal::Settings') or (r['cls'] == 'c' and r['raw'].startswith('WKBundleSet') and r['raw'] != 'WKBundleSetClient'))),
 ("S2 Foundation: host C API client tables (WK*Set*Client, providers)", "B-foundation (needs fields on host objects in hot Configuration.hpp)",
  lambda r: avail(r) and r['cls'] == 'c' and re.search(r'Set\w*Client$|SetClient$|SetProvider$', r['raw'])),
 ("P  Partial implementations that still reach NotImplemented (unclaimed)", "partial",
  lambda r: r['partial'] and not r['claimed']),
]
assigned = collections.OrderedDict((c[0], []) for c in CHUNKS)
rest = []
for r in rows:
    for name, cls, f in CHUNKS:
        if f(r): assigned[name].append(r); break
    else: rest.append(r)
def line(r, extra=None):
    loc = f"{r['file'].replace('core/libs/prx/libSceNKWebKit/', '')}:{r['line']}"
    prs = []
    if r['claimed']: prs.append("claimed-by=" + ",".join(map(str, r['claimed'])))
    if r['mention']: prs.append("touched-by=" + ",".join(map(str, r['mention'])))
    kc = kclaim.get(r['klass'])
    if not r['claimed'] and kc and r['klass'] not in ('WebCore', 'WTF', 'JSC', 'Inspector'): prs.append("class-claimed-by=" + ",".join(map(str, kc)))
    if not prs: prs.append("prs=none")
    return f"  {r['dem']}  [{loc}] sym={r['name']} " + " ".join(prs) + "\n"
out = open(f'{D}/chunks.txt', 'w')
summary = []
for name, cls, f in CHUNKS:
    v = assigned[name]
    out.write(f"## {name} [{cls}] ({len(v)})\n")
    for r in sorted(v, key=lambda r: r['dem']): out.write(line(r))
    summary.append((name, cls, len(v)))
groups = collections.OrderedDict()
for r in sorted(rest, key=lambda r: (r['g'], bool(r['claimed']), r['dem'])):
    key = (r['g'], r['k'], 'claimed' if r['claimed'] else 'unclaimed')
    groups.setdefault(key, []).append(r)
for (g, k, st), v in groups.items():
    out.write(f"## {g} [{k}] {st} ({len(v)})\n")
    for r in v: out.write(line(r))
    summary.append((f"{g} {st}", k, len(v)))
out.close()
tot = sum(n for _, _, n in summary)
for s in summary: print(f"{s[2]:5} [{s[1]}] {s[0]}")
print('total lines', tot)
json.dump({k: [r['name'] for r in v] for k, v in assigned.items()}, open(f'{D}/chunk_members.json', 'w'))
