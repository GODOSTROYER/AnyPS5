# libSceIcu scout: claims, infrastructure, chunk plan

Checkout `/home/user/AnyPS5`, branch `wip/libs`, `origin/main` = upstream main `184c5100c1` (not edited).
`python3 tools/progress.py --module libSceIcu` → 409/2766 (2357 todo).
Working files (all under `/tmp/claude-0/-home-user-anyps5/60ad523f-cd0f-5331-b77f-9ff5dd0c4d9d/scratchpad/scout/icu/`):

| File | Content |
| --- | --- |
| `stubs_main.json`, `stubs_full.json` | every todo name on main with file:line, demangled name, class, claiming PRs, NID / recovered symbol for placeholders |
| `claims.jsonl` | one row per PR: merge base, `impl` (todo on main and base, done in head), `removed` (todo in base, gone from head), `touched` (body changed, still todo) |
| `claimed_by.json` | stub → claiming PRs |
| `named_unknowns.txt` | 540 placeholder NIDs → ICU 68.2 mangled names |
| `chunks.txt` | every unclaimed stub listed by chunk, with file:line, NID and touching PRs |
| `unclaimed_by_group.txt` | unclaimed stubs per class |
| `claimfast.sh`, `claimcmp2.py`, `inv.py`, `nidmatch.py`, `nidclaims.py`, `chunks.py` | scripts that regenerate everything |

## 1. Claims by open PRs

### Method

- PR set: `git diff --name-only origin/main...refs/prs/N -- core/libs/prx/libSceIcu` over all 2384 refs in `open_prs.txt` gives **90 open PRs** (89 touch a non-test `.cpp`; 35 touch `LegacyExports.cpp`). The brief says 71. The 90 match the earlier scout list `scout/pr_files_all.txt`. The difference is probably a different filter (for example, PRs that claim at least one stub: 55).
- For each PR (`icu/claimfast.sh N`):
  1. `MB=$(git merge-base origin/main refs/prs/N)`.
  2. `git archive` the head's and the merge base's `core/libs/prx/libSceIcu` into separate trees.
  3. Run main's `tools/progress.py --root <tree> --module libSceIcu --json` on both trees.
  4. A stub counts as claimed when it is todo on main and either done in the head but not in the base, or present in the base and absent from the head (renamed or removed).

  Stale bases are handled because every PR is compared with its own merge base. One PR (#14123) has a base with only 678 of main's todo names.
- Comparing bodies with the old `claimcmp.py` took minutes per PR (one regex per name). `claimcmp2.py` parses all definitions in a single pass, so the 90 PRs ran in 64 s with `-P 8`.
- Placeholder NIDs were also checked by NID: `nidclaims.py` hashes every done `_nid_postfix` name in each head. No PR implements a placeholder NID under another name.

### Per-class counts (stubs on main)

| Class | Total | Claimed | of which only by #14144/#14340/#14443/#21959 | Unclaimed |
| --- | ---: | ---: | ---: | ---: |
| C++ `icu_68::` in LegacyExports.cpp | 1262 | 856 | 851 | **406** |
| C++ `icu_68::` in other files (partial: `CaseMap`, `BreakIterator::create*`, `FilteredNormalizer2` queries, `Normalizer2Factory::getImpl`) | 11 | 0 | 0 | **11** |
| C in LegacyExports.cpp | 185 | 112 | 10 | **73** |
| C in other files (mostly partial: a `NotImplemented` path on bad guest pointers or missing data) | 245 | 65 | 5 | **180** |
| `sceIcuLegacyUnknown_*` | 654 | 30 | 22 | **624** (512 now named, 112 still unnamed) |
| **Total** | **2357** | **1063** | 888 | **1294** |

- 55 of the 90 PRs claim at least one stub.
- Mega-PRs:
  - **#21959** (frankea, "implement 481 data-free ICU 68 exports", 31 commits, last 2026-11-29, base 417 commits behind main): 382 implemented plus 3 removed. It claims 330 C++ (UnicodeString 97, UVector 34, UCharCharacterIterator 25, Edits 25, UVector32 19, MaybeStackArray 19, CharString 17, BytesTrie 14, UCharsTrie 13, ...) and 55 C (utext 23, utrace 10, utrie2 9, uprv 6, uenum 5).
  - **#14144** (384), **#14340** (835), **#14443** (922 plus 22 placeholders removed): all by PrivacyOnion. Their merge bases are **10,502 commits behind main** and their last commits are from 2026-11-01 to 2026-11-16. They overlap #21959 and on their own hold **551** more stubs, for example UnicodeSet 98, Locale 48, ICUService 33, UCharsTrieBuilder 28, StringCharacterIterator 20 and the ICU service framework.
- Other claimers (impl/removed):
  - #18400 ucnv (20/10); #24297 (5/24); #23900 utext (20/2).
  - The #19562–#19720 series and #16971, #18210, #23196, #26131, #26173: ubrk 14 each (duplicated work).
  - #18208 (19); #14123 res_* (10); #24255 (12); #28425 utrie2 (12); #25524 and #26378 (8 each); #17297 (renames 8 placeholders, still stubs).
  - Full table in `claims.jsonl`.
- 156 unclaimed stubs are still *touched* by open PRs without completing them (mostly Calendar/Collator/DateFormat/NumberFormat/StringSearch guest-pointer fixes: #27178–#27186, #27653–#27659, #19670, #26173). See `touched_unclaimed.json`.

## 2. Infrastructure on main

There is **no guest object model for C++ classes on main**. The C++ exports it has use four patterns.

1. **Host handles to the bundled ICU** (3rdparty/icu = ICU 78.1, commit `049e0d6a`):
   - `Normalizer2Accessors.cpp:43,52` reinterpret_casts host `icu::Normalizer2*`/`Normalizer2Impl*` to opaque guest pointers. Every member export calls the host method *non-virtually* (`native->icu::Normalizer2::composePair(...)`, `Normalizer2Accessors.cpp:137-206`).
   - `FilteredNormalizerQueries.cpp:11-16` uses `dynamic_cast` on the host object and throws `NotImplemented` for non-filtered objects. That is why `composePair`, `isInert` and `hasBoundaryBefore` still count as todo.
   - `CaseMapping.cpp:105-124` calls host `ustrcase_map` and throws when an `Edits*` is passed. That is why the three `CaseMap::*` exports are still todo.
2. **Guest-layout C structs**:
   - `HashTable.hpp:21-46`: `UHashtable` is 80 bytes and `UHashtableObject` is 88 bytes, which is exactly ICU 68's `Hashtable {UHashtable* hash; UHashtable hashObj;}`.
   - `include/StringPiece.hpp:9`: `{const char* data; int32 length}`. Used by `StringPiece.cpp:34` (`operator==` with checked guest copies).
3. **Read-only decoder for guest `UnicodeString`**:
   - `UnicodeStringHash.cpp:12-60` (anonymous namespace). It reads 64 bytes: flags at offset 8, stack buffer at 10 (27 units), long length at 12, array at 24, `kIsBogus=1`, `kUsingStackBuffer=2`, length shift 5. It copies the result into a host `icu::UnicodeString`.
   - There is no writer: nothing on main constructs, grows, or frees a guest `UnicodeString`.
4. **Class IDs and vtables**:
   - `ClassIds.cpp:5-6`: class IDs are addresses of host `static char`s.
   - `uprv_deleteUObject` (`LegacyExports.cpp:1114-1125`) is the only code that touches a guest vtable. It reads slot 1 (the deleting destructor) of a guest object and calls it as `APS5_VABI`.
   - Main builds **no guest-visible vtables or RTTI**, so it has no `APS5_VABI` thunk tables.

Other facts about the bundled ICU:

- `APS5_VABI` is `sysv_abi` on Windows and empty elsewhere (`libc/include/general/VabiMacros.hpp`). A host ICU vtable is therefore not guest-callable on Windows, and on Linux it is guest-callable only by accident, if the slot order matches ICU 68.
- `cmake/Icu.cmake` builds `icu_common` with `UCONFIG_NO_FILE_IO=1` (line 142). The only embedded data files are `nfkc.nrm`, `nfkc_cf.nrm`, `uemoji.icu` and `ulayout.icu` (lines 7-20).
- The bundle has no locale, resource, break-rule, collation, converter or currency data.
- `brkiter`, `rbbi`, `normlzr`, `caniter`, `serv*`, `resbund`, `uchriter` and `schriter` are not compiled.

**What blocks `UnicodeString(const char16_t*, int)`, `doAppend`, `setTo` and `unBogus` today:**

- A constructor must write a vptr into the guest's 64-byte storage. That vptr must point to a guest-callable vtable in ICU 68's `Replaceable` slot order, with `APS5_VABI` entries and Itanium RTTI for `dynamic_cast` and exceptions.
- Growing the string needs ICU 68's refcounted heap-buffer layout: an `int32` refcount before `fArray`, allocated through `uprv_malloc` with the `u_setMemoryFunctions` allocator.
- Freeing needs `uprv_free`, which on main is the placeholder `KJtZG+ElX+k` (see §3).
- `unBogus` needs the flag rules for the stack and heap forms.
- None of this exists on main.

**Open PRs with a UnicodeString layout model:**

- Only #21959 (active) and the stale #14144, #14340 and #14443 have one. A grep of all 90 heads for `lengthAndFlags|UsingStackBuffer|StackBufferCapacity` finds no other PR outside `UnicodeStringHash.cpp`.
- #21959 adds `Icu::Abi::UnicodeString` (`UnicodeString.hpp`, a 64-byte struct with static_asserts, plus `Append`, `Replace`, `CloneBuffer`, `Release`), `Object.hpp/.cpp` (`VirtualTable<N>` at `Object.cpp:130`, `Vtable_nid_no_patch` at `:153`, `UnicodeStringTable` at `:172`, RTTI `TypeInfo`/`DerivedTypeInfo`, `Initialize_nid_no_patch`), and the Vector, Vector32, CharString, Edits, BytesTrie, UCharsTrie, ByteSink, Appendable, CharacterIterator, Text and Trie2 models.
- Its vtable entries are direct pointers to the `APS5_VABI` exports, which is the right ABI on Windows. Unimplemented slots go to `UnsupportedType_nid_no_patch`.
- **That is the foundation to build on (F1).** Avoid the stale three: they are 10.5k commits behind, duplicate #21959, and add their own Locale and UnicodeSet models (LocaleObject.cpp, UnicodeSet.cpp) that nothing current depends on.

## 3. Naming the 654 placeholders (new)

- `compute_nid` (`tools/nid_names.py:201`) over ICU 68.2 Ubuntu symbols finds almost nothing. I hashed both `nm -D` and the full `nm` symtab, including hidden `t` symbols, `_68`-stripped C names and libc++ `std::__1` string variants: only 2 hits, `uprv_free` (`KJtZG+ElX+k`) and `utrie_swap` (`meZ2WMyv4mk`).
- **Inline header functions emitted out of line** name most of them. The console's Clang build exported weak copies of ICU's inline functions. I compiled every ICU 68.2 header (public headers from the release tarball, plus `common/`, `i18n/` and `io/` headers from a sparse clone of tag `release-68-2`, commit `84e1f26e`) with `g++ -fkeep-inline-functions -O0` and hashed the emitted symbols. That names **540 of 654** (`named_unknowns.txt`).
  - UnicodeString 139, Normalizer2Impl 48, Hashtable 28, UCharsTrie 26, Edits 24, CharString 21, BytesTrie 20, UVector32 15, StringPiece 15, ResourceTracer 15, ReorderingBuffer 15, UnicodeSet 13, ParsePosition 13, ConstChar16Ptr 10, Char16Ptr 10, and others.
  - 28 of the 540 are already claimed: 8 renamed by #17297 and 20 removed by #14443. That leaves **512 named and unclaimed**.
  - The remaining 112 are probably template instantiations (`MaybeStackArray<T,N>`, `LocalPointer<T>`, `MemoryPool`) or inline functions defined only in `.cpp` files. They could be found by explicit instantiation with the same flag.
- Commands:
  ```
  curl -L .../release-68-2/icu4c-68_2-Ubuntu20.04-x64.tgz
  git clone --depth 1 --branch release-68-2 --filter=blob:none --sparse https://github.com/unicode-org/icu
  icu/inl2/one.sh <header>   # g++ -fkeep-inline-functions per header, -DU_COMMON_IMPLEMENTATION and -DU_I18N_IMPLEMENTATION
  python3 icu/nidmatch.py icu/unknown_nids.txt icu/allcand.txt
  ```
- The debt line "650 match no ICU 68.2 symbol" (`docs/dev/debt/libSceIcu.md`, Older callable exports) should change to cite this method.

## 4. Chunks (unclaimed stubs only; full lists in `chunks.txt`)

### Rules for every chunk

- Put the new code in new `.cpp` files.
- Delete the stubs from `LegacyExports.cpp`. Pure deletions in distinct regions merge cleanly; 35 open PRs touch that file.
- For a placeholder, also remove the `sceIcuLegacyUnknown_X` stub and its `APS5_EXPORT`, and define the mangled `_nid_postfix` name.
- Debt notes go in fragments under `docs/dev/debt/changes/`.
- Run `tools/pr_overlap.py --names` first.

### Order by feasibility

**A: implementable now with existing models**

| # | Chunk | n | Model / approach | Files |
| --- | --- | ---: | --- | --- |
| A1 | Normalizer2Impl code-point queries plus `Hangul` (getNorm16, getRawNorm16, getFCD16, getFCD16FromNormData, hasFCDBoundaryBefore/After, isCompInert, isDecompInert, isFCDInert, getCCFromYesOrMaybeCP, singleLeadMightHaveNonZeroFCD16, hangulLVT, hasDecompBoundaryAfter(int), isCanonSegmentStarter, getCanonValue; 8 Hangul statics) | 22 | host handle, same pattern as Normalizer2Accessors.cpp; 17 are placeholders | new `Normalizer2ImplQueries.cpp`, `Hangul.cpp` |
| A2 | Normalizer2Impl UTF-16/UTF-8 span queries (composeQuickCheck, find{Next,Previous}{Comp,FCD}Boundary, getPreviousTrailCC×2, hasCompBoundary{Before,After}×4, nextFCD16, previousFCD16) plus factories (Normalizer2::getNFKC/NFKDInstance, getInstance(pkg,name,mode) for built-in names, Normalizer2Factory::getFCC/FCDInstance, getNFCImpl) plus FilteredNormalizer2 getCombiningClass/hasBoundaryAfter/isNormalizedUTF8 | 22 | host handle; nfkc.nrm is embedded | new `Normalizer2ImplSpans.cpp`, `Normalizer2Factories.cpp` |
| A3 | `Char16Ptr` 10, `ConstChar16Ptr` 10, `StringPiece` 13 inline (ctors C1/C2, get, operator T*, set, clear, remove_prefix, substr, data, size, length) | 33 | 8-byte pointer wrapper; `Icu::StringPiece` already exists | new `CharPointers.cpp`, `StringPieceInline.cpp`. Do not edit StringPiece.cpp (#21959 does). |
| A4 | `Hashtable` inline (ctors ×9, init, initSize, dtor ×2, count, equals, find, get, geti, remove, removei, removeAll, nextElement, set*Comparator/Deleter) | 25 | the guest `UHashtableObject` in HashTable.hpp is ICU 68's Hashtable layout; forward to main's `uhash_*`. `puti` is excluded because it copies a UnicodeString. | new `Hashtable.cpp` (#21959 adds `Hash.cpp`, so avoid that name) |
| A5 | `ResourceTracer` (ICU 68 default `U_ENABLE_TRACING=0`: inline no-ops, so progress counts them inert) plus `uprv_free` plus `utrie_swap` | 16 | none; `uprv_free` pairs with main's `uprv_malloc` allocator; `utrie_swap` is in the bundled `utrie_swap.cpp` | new `ResourceTracer.cpp`; Configuration.cpp is the natural home for `uprv_free` but put it in a new file |
| A6* | Pointer-failure partials: ucfpos 7, ufieldpositer 3, ucsdet 5, uscript 4, unorm2 2, uset 2, uhash caseless 2 | 25 | already functional. The only `NotImplemented` paths are unreadable/unwritable guest pointers (e.g. `ConstrainedFieldPosition.cpp:57-66`, `CharsetDetection.cpp:12-21`, `Script.cpp:20-61`). Switching those to `std::invalid_argument`, as StringPiece.cpp and Normalizer2Accessors.cpp do, completes them. | existing files; 2 touched by open PRs |
| A7* | Same for u_* UTF-16 helpers (Copy.cpp 5, Utf16Search.cpp 8, Tokenize.cpp 5, Invariant.cpp 2, Utf16, Unescape, Set, ConverterHelpers) | 24 | same | 10 touched by open PRs (#27653-series and others) |

\* A6 and A7 are policy-sensitive: they change failure handling, not features. Ask a maintainer before counting them.

**B: needs a model derivable from ICU 68.2 source**

| # | Chunk | n | Needs |
| --- | --- | ---: | --- |
| B0 | Normalizer2Impl norm16 predicates (isDecompYes, isMaybe, isCompNo, getCompositionsList*, getMapping, norm16HasCompBoundary*, ...) | 31 | ICU 78 adds `minMaybeNo` and `IX_MIN_MAYBE_NO` (bundled `normalizer2impl.h:469`; absent in 68.2). The static constants (`INERT`, `JAMO_L`, `JAMO_VT`, `MIN_NORMAL_MAYBE_YES`, `DELTA_SHIFT`) are unchanged, so the ~6 static ones are A. Instance predicates on host-encoded norm16 need a 68-vs-78 semantic check. |
| B1a/b | UnicodeString inline I: ctors (nullptr, `uint16_t*` aliases), setTo, append, insert, remove, replace, operators, setLength, getArrayStart, findAndReplace | 64 (2×32) | **F1 = #21959**: forward to its doAppend/doReplace/... |
| B2a/b | UnicodeString inline II: compare, caseCompare, indexOf, lastIndexOf, startsWith, endsWith, extract, tempSubString, charAt, length, isEmpty, hashCode, ... | 70 (2×35) | F1 |
| B3 | UnicodeString codepage ctors and extract (8 with `UConverter*` or codepage), caseMap, foldCase, doCaseCompare, `operator+`, `Edits::Iterator::toString`, FullCaseFoldingIterator 3, `Hashtable::puti`, `CaseMap` ×3 (Edits path) | 28 | F1 plus the #21959 Edits model; codepage parts also need ucnv (converter data absent, C risk) |
| B4 | UnicodeString-based normalization: Normalizer static API (normalize, compose, decompose, quickCheck, isNormalized, concatenate, compare), FilteredNormalizer2 UnicodeString methods, Normalizer2::getRawDecomposition and normalize, Normalizer2Impl::decompose(UnicodeString) | 38 | F1: read the guest string into host ICU, call the host normalizer, write the result back. The FilteredNormalizer2 ctor and dtors need an object model. |
| B5a/b | ReorderingBuffer (15+13) plus buffer algorithms (compose, decompose×4, makeFCD, recompose, composeUTF8, decomposeShort, addComposites, ...) | 56 (2×28) | F1 plus a port of ICU 68 code onto a guest ReorderingBuffer; depends on A1 and B0 |
| B6 | Normalizer iterator object (ctors, first/last/next/previous, setText, clone, ==, dtors) | 37 | F1 plus CharacterIterator (partial in #21959, complete only in the stale PRs) |
| B7 | CanonicalIterator | 16 | F1 plus A4 plus A1; port caniter.cpp 68.2 |
| B8a/b | BytesTrie 20, UCharsTrie 26, UCharsTrieBuilder 1 inline | 47 | #21959's trie layouts |
| B9a/b | CharString 20, Edits 23, UVector 8, UVector32 15, UStack 5 inline | 71 | #21959 models |
| B10a/b | UObject, ParsePosition, ErrorCode, CharacterIterator, ForwardCharacterIterator, Replaceable, UMemory, Appendable, ByteSink, CheckedArrayByteSink, UnicodeStringAppendable, ByteSinkUtil, ICU_Utility inline | 46 | #21959 vtables; ParsePosition and ErrorCode non-inline parts are only in the stale PRs |
| B11 | Locale model (data-free part) plus LocaleBuilder 7, LocaleBased 5, LocaleMatcher 7 | 50 | ICU 68 `Locale` (224-byte) model. **Overlaps the stale #14340/#14443 LocaleObject.cpp** (48 Locale claimed). |
| B12 | UnicodeSet pattern/property (13) plus inline (12) plus UnicodeSetIterator inline 3 | 28 | UnicodeSet model exists **only in stale #14340/#14443** (98 claimed) |

**C: needs data the project does not ship, or unknown console behaviour**

| # | Chunk | n |
| --- | --- | ---: |
| C1 | Break iteration: BreakIterator, RBBI, filtered builders, dictionary matchers, ubrk leftovers, u_strToTitle. No break rules or dictionaries. | 118 |
| C2 | Resource bundles: ResourceBundle 38, ures 29, Resource*, StackUResourceBundle, udata. No resource data; 18 touched by open PRs. | 101 |
| C3 | Locale services, display names, likely subtags: ICULocaleService, ICUService leftovers, LocaleKey*, ulocimp, uloc display, Locale::getDisplay* | 55 |
| C4 | Formatting, collation, search, IDNA, currency C APIs: ucal, udat, unum*, udatpg, udtitvfmt, ulistfmt, uplrules, ureldatefmt, uldn, ucol, usearch, uidna, ucurr, ufmtval, uprv currency, unisets. 107 touched by open PRs. | 121 |
| C5 | ucnv leftovers. Converter data absent; #18400 and #24297 are active in this area. | 24 |
| C6 | Mutex/UMutex (guest `std::mutex` layout) and utext providers (`openUnicodeString`, `openReplaceable`, `openCharacterIterator` need F1; `openUTF8` is close to the #23900 area) | 14 |

The 112 still-unnamed placeholders are skipped.

## 5. Totals and recommendation

- **Implementable now without overlapping any open PR:** A1 to A5 = **118**. B0's static subset adds about 6.
  - A6 and A7 add **49** if maintainers accept the switch to `invalid_argument`.
- **After #21959 lands** (or stacked on `refs/prs/21959`; no function overlap): B1 to B10 = **about 473**, plus about 25 of B0.
- **Blocked by stale-PR overlap:** B11 and B12, 78. They would also free 551 stubs held only by #14144, #14340 and #14443 if those are closed.
- **Data-bound:** C, about 433.
- **Realistic no-overlap total today: about 120 to 170**; about 600 more once #21959 merges.

**Top 3 to start in parallel** (separate files, no shared stubs):

1. **A1** Normalizer2Impl code-point queries plus Hangul (22). The proven host-handle pattern exists; tests can compare with host ICU.
2. **A3** Char16Ptr, ConstChar16Ptr and StringPiece inline (33). Trivial POD semantics and a large count per hour.
3. **A4** Hashtable inline (25). Reuses main's guest `UHashtable` model and `uhash_*`.

A2 (22) is the next parallel chunk, then A5 (16).

## 6. Risks

- **Host-handle model:** guest code compiled against ICU 68 headers inlines field reads of `Normalizer2Impl`, `Normalizer2` and similar classes at ICU 68 offsets. On a host ICU 78 object those reads return garbage. Only out-of-line calls are covered. Unicode 17 data versus ICU 68's Unicode 13 also changes results; record this in debt.
- **norm16 encoding (B0):** ICU 74+ added `minMaybeNo`. Do not mirror ICU 68 predicates on host norm16 values without checking.
- **Placeholder renames:** each chunk must rename its own placeholders. Do not touch the 8 renamed by #17297 or the 22 removed by #14443. A single mass-rename PR would conflict with every chunk.
- **#21959 scale:** it is about 10.5k lines and still moving. Stacked chunks may need rework. The stale #14144, #14340 and #14443 hold 551 stubs; ask maintainers to close them before taking the Locale, UnicodeSet or service areas.
- **Hotspot:** `LegacyExports.cpp` is touched by 35 open PRs and `include/LegacyExports.hpp` by many. Keep edits to deletions.
- **PR count:** the brief says 71 open PRs; the scan finds 90 touching the directory. Every one of the 90 was scanned, so no claim is missed.
- **Tracing (A5):** if the console enabled `U_ENABLE_TRACING`, `ResourceTracer` would not be a no-op. ICU 68's default and the Ubuntu build have it off.
