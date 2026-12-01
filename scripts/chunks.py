import json, re
from collections import defaultdict, Counter
rows=[r for r in json.load(open('icu/stubs_full.json')) if not r['claimed'] and r['cls']!='unknown']
touched=json.load(open('icu/touched_unclaimed.json'))
def m(r, pat): return re.search(pat, r['dem'])
N2_CP = r'Normalizer2Impl::(getFCD16|getNorm16|getRawNorm16|hasCompBoundaryBefore\(int\)|hasCompBoundaryAfter\(int, signed char\)|hasFCDBoundary(After|Before)|is(Comp|Decomp|FCD)Inert|getCCFromYesOrMaybeCP|singleLeadMightHaveNonZeroFCD16|hangulLVT|getFCD16FromNormData|hasDecompBoundaryAfter\(int\)|isCanonSegmentStarter|getCanonValue)\b'
N2_RANGE = r'Normalizer2Impl::(composeQuickCheck|findNext|findPrevious|getPreviousTrailCC|hasCompBoundaryAfter\((char16_t|unsigned char) const|hasCompBoundaryBefore\((char16_t|unsigned char) const|nextFCD16|previousFCD16)'
N2_FACT = r'(Normalizer2::get(NFKC|NFKD)Instance|Normalizer2::getInstance\(char|Normalizer2Factory::get(FCC|FCD)Instance|Normalizer2Factory::getNFCImpl|FilteredNormalizer2::(getCombiningClass|hasBoundaryAfter|isNormalizedUTF8))'
N2_N16 = r'Normalizer2Impl::(getAlgorithmicDelta|getCC\(|getCCFrom(NoNo|NormalYesOrMaybe|YesOrMaybe)\(|getCompositionsList|getMapping|getTrailCCFromCompYesAndZeroCC|hasCompBoundaryBefore\(int, unsigned short|is(AlgorithmicNoNo|CompNo|CompYesAndZeroCC|DecompNoAlgorithmic|DecompYes|DecompYesAndZeroCC|HangulLV|HangulLVT|Inert|JamoL|JamoVT|Maybe|MaybeOrNonZeroCC|MostDecompYesAndZeroCC|TrailCC01ForCompBoundaryAfter)\(unsigned short|mapAlgorithmic|norm16Has)'
rules = [
 ('A1 Normalizer2Impl code-point queries + Hangul', 'A', lambda r: m(r, N2_CP) or r['grp']=='Hangul'),
 ('A2 Normalizer2Impl UTF-16/UTF-8 range queries + normalizer factories', 'A', lambda r: m(r, N2_RANGE) or m(r, N2_FACT)),
 ('A3 Char16Ptr/ConstChar16Ptr/StringPiece inline', 'A', lambda r: r['cls']=='unknown-named' and r['grp'] in ('Char16Ptr','ConstChar16Ptr','StringPiece')),
 ('A4 Hashtable inline over guest UHashtable', 'A', lambda r: r['grp']=='Hashtable' and 'puti' not in r['dem']),
 ('A5 ResourceTracer no-ops + uprv_free + utrie_swap', 'A', lambda r: r['grp'] in ('ResourceTracer','uprv_free','utrie_swap')),
 ('A6* pointer-failure partials: ucfpos/ufieldpositer/ucsdet/uscript/unorm2/uset/uhash', 'A-policy', lambda r: r['cls']=='c' and r['grp'] in ('ucfpos','ufieldpositer','ucsdet','uscript','unorm2','uset','uhash')),
 ('A7* pointer-failure partials: u_* UTF-16 string helpers', 'A-policy', lambda r: r['cls']=='c' and r['grp']=='u' and 'strToTitle' not in r['dem']),
 ('B0 Normalizer2Impl norm16 predicates (68 vs 78 norm16 encoding)', 'B', lambda r: m(r, N2_N16)),
 ('B1 UnicodeString inline I (ctors, setTo, append, insert, remove, replace)', 'B/F1', lambda r: r['cls']=='unknown-named' and r['grp']=='UnicodeString' and re.search(r'UnicodeString::(UnicodeString|setTo|append|insert|remove|replace|setCharAt|truncate|trim|operator\+=|operator=|setToEmpty|setZeroLength|setShortLength|setLength|getArrayStart|findAndReplace|removeBetween|retainBetween|replaceBetween|moveIndex32|padLeading|padTrailing|reverse|fastCopyFrom|getTerminatedBuffer|getBuffer|releaseBuffer|swap|setArray|addRef|removeRef|refCount|setToBogus|operator)', r['dem'])),
 ('B2 UnicodeString inline II (compare, search, extract, accessors)', 'B/F1', lambda r: r['cls']=='unknown-named' and r['grp']=='UnicodeString'),
 ('B3 UnicodeString codepage/case members', 'B/F1', lambda r: r['cls']=='cpp' and r['grp'] in ('UnicodeString','operator','FullCaseFoldingIterator','Edits') or (r['grp']=='Hashtable' and 'puti' in r['dem'])),
 ('B4 UnicodeString-based normalization (Normalizer statics, FilteredNormalizer2, Normalizer2)', 'B/F1', lambda r: (r['grp']=='Normalizer' and re.search(r'Normalizer::(normalize|compose|decompose|quickCheck|isNormalized|concatenate|compare)\(', r['dem'])) or r['grp'] in ('FilteredNormalizer2','Normalizer2','Normalizer2Factory') or re.search(r'Normalizer2Impl::decompose\(icu_68::UnicodeString', r['dem'])),
 ('B5 ReorderingBuffer + buffer-based Normalizer2Impl algorithms', 'B/F1', lambda r: r['grp'] in ('ReorderingBuffer','Normalizer2Impl')),
 ('B6 Normalizer iterator object', 'B/F1+CharacterIterator', lambda r: r['grp']=='Normalizer'),
 ('B7 CanonicalIterator', 'B/F1', lambda r: r['grp']=='CanonicalIterator'),
 ('B8 Trie inline (BytesTrie, UCharsTrie, UCharsTrieBuilder)', 'B/21959', lambda r: r['cls']=='unknown-named' and r['grp'] in ('BytesTrie','UCharsTrie','UCharsTrieBuilder')),
 ('B9 CharString/Edits/UVector/UVector32/UStack inline', 'B/21959', lambda r: r['cls']=='unknown-named' and r['grp'] in ('CharString','Edits','UVector','UVector32','UStack')),
 ('B10 UObject/ParsePosition/ErrorCode/iterator/sink inline', 'B/21959', lambda r: r['cls']=='unknown-named' and r['grp'] in ('ParsePosition','ErrorCode','CharacterIterator','ForwardCharacterIterator','Replaceable','UObject','UMemory','Appendable','ByteSink','CheckedArrayByteSink','UnicodeStringAppendable','ByteSinkUtil','ICU_Utility')),
 ('B11 Locale object model (data-free part) + LocaleBuilder + LocaleBased', 'B/stale-overlap', lambda r: r['grp'] in ('Locale','LocaleBuilder','LocaleBased','LocaleMatcher') and not re.search(r'getDisplay', r['dem'])),
 ('B12 UnicodeSet pattern/property + iterator inline', 'B/stale-overlap', lambda r: r['grp'] in ('UnicodeSet','UnicodeSetIterator')),
 ('C1 Break iteration (BreakIterator, RBBI, filtered builders, dictionary matchers, ubrk)', 'C-data', lambda r: r['grp'] in ('BreakIterator','RuleBasedBreakIterator','SimpleFilteredBreakIteratorBuilder','FilteredBreakIteratorBuilder','DictionaryMatcher','BytesDictionaryMatcher','UCharsDictionaryMatcher','ubrk') or 'strToTitle' in r['dem']),
 ('C2 Resource bundles (ResourceBundle, ures, Resource*, StackUResourceBundle, udata)', 'C-data', lambda r: r['grp'] in ('ResourceBundle','ures','ResourceArray','ResourceTable','ResourceValue','ResourceSink','StackUResourceBundle','udata')),
 ('C3 Locale services + display names + likely subtags (ICULocaleService, ICUService, LocaleKey*, ulocimp, uloc, Locale::getDisplay*)', 'C-data', lambda r: r['grp'] in ('ICULocaleService','ICUService','LocaleKey','LocaleKeyFactory','ICUResourceBundleFactory','LocaleUtility','ulocimp','uloc') or (r['grp']=='Locale')),
 ('C4 Formatting/collation/search/IDNA/currency C APIs', 'C-data', lambda r: r['grp'] in ('ucal','udat','unum','unumf','unumsys','udatpg','udtitvfmt','ulistfmt','uplrules','ureldatefmt','uldn','ucol','usearch','uidna','ucurr','ufmtval','uprv','unisets')),
 ('C5 Converters (ucnv)', 'B/C', lambda r: r['grp']=='ucnv' or (r['cls']=='c' and r['grp']=='u')),
 ('C6 Mutex/UMutex + utext providers', 'C', lambda r: r['grp'] in ('Mutex','UMutex','utext')),
]
assigned=defaultdict(list); left=[]
for r in rows:
    for name, cls, f in rules:
        if f(r): assigned[name].append(r); break
    else: left.append(r)
out=open('icu/chunks.txt','w')
for name, cls, f in rules:
    v=assigned[name]
    files=Counter(r['file'] for r in v)
    t=sum(1 for r in v if r['name'] in touched)
    print(f"{len(v):4} [{cls}] {name}  touched-by-open-PR={t}  files={dict(files.most_common(4))}")
    out.write(f"## {name} [{cls}] ({len(v)})\n")
    for r in sorted(v, key=lambda r:r['dem']):
        out.write(f"  {r['dem']}  [{r['file']}:{r['line']}]" + (f" NID={r['nid']} sym={r['sym']}" if 'sym' in r else '') + (f" touched-by={touched[r['name']]}" if r['name'] in touched else '') + "\n")
print('left', len(left), Counter(r['grp'] for r in left))
