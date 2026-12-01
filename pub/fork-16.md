### What

Implements 45 ICU 68 normalization exports in libSceIcu: the static and code point `Normalizer2Impl` predicates, the `Hangul` helpers, the `Normalizer2Impl` boundary and span queries, the normalizer factories and three `FilteredNormalizer2` queries. Four more exports stay throwing; see "Still throwing" below.

This combines three earlier drafts (static predicates, code point and Hangul queries, and boundary queries with factories), which are one topic and conflicted with each other. All code is in new files. `LegacyExports.cpp` and `include/LegacyExports.hpp` only lose the replaced stubs.

- **Static norm16 predicates (5)**, from ICU 68.2 [normalizer2impl.h](https://github.com/unicode-org/icu/blob/84e1f26ea77152936e70d53178a816dbfbf69989/icu4c/source/common/normalizer2impl.h): `getCCFromNormalYesOrMaybe`, `getCCFromYesOrMaybe`, `isInert`, `isJamoL` and `isJamoVT`. They compute only from the `norm16` argument, using ICU 68.2's constants (`INERT`, `JAMO_L`, `JAMO_VT`, `MIN_NORMAL_MAYBE_YES`, `OFFSET_SHIFT`). They read no normalization data, so the bundled ICU 78.1 encoding does not affect them.
- **Hangul helpers (8):** `decompose`, `getRawDecomposition`, `isHangul`, `isHangulLV`, `isJamo`, `isJamoL`, `isJamoT` and `isJamoV` copy ICU 68.2's arithmetic. The decompositions are written through `GuestCopyOut`.
- **Normalizer2Impl code point queries (10):** `getCCFromYesOrMaybeCP`, `getFCD16`, `getFCD16FromNormData`, `hasFCDBoundaryAfter`, `hasFCDBoundaryBefore`, `isCompInert`, `isDecompInert`, `isFCDInert`, `singleLeadMightHaveNonZeroFCD16` and `isCanonSegmentStarter`. They call the bundled ICU 78.1 members on the host `Normalizer2Impl`, which is main's existing host-handle model.
- **Normalizer2Impl range queries (13):** `composeQuickCheck`, the four comp and FCD boundary finders, `getPreviousTrailCC` (UTF-16 and UTF-8), `hasCompBoundaryAfter` and `hasCompBoundaryBefore` (UTF-16 and UTF-8), `nextFCD16` and `previousFCD16`.
  - Guest text is copied in through `GuestCopyIn`, and returned pointers are mapped back by offset.
  - The boundary finders and bounded quick check copy the supplied range before calling ICU; the single-code-point queries copy at most four leading or eight trailing code units. The FCD16 cursor helpers copy only the code units they inspect.
  - The FCD16 cursors are read and written through checked copies.
- **Factories (6):** `Normalizer2::getInstance`, `getNFKCInstance` and `getNFKDInstance`, and `Normalizer2Factory::getFCCInstance`, `getFCDInstance` and `getNFCImpl`.
  - `getInstance` follows ICU 68.2's argument handling.
  - It throws for a package, or for a name other than `nfc`, `nfkc` or `nfkc_cf`, because this build has no data file for those.
- **FilteredNormalizer2 (3):** `getCombiningClass`, `hasBoundaryAfter` and `isNormalizedUTF8`, with the same filtered-object check as the existing `FilteredNormalizerQueries.cpp`.
- **Placeholders:** 23 of these exports were unnamed `sceIcuLegacyUnknown_*` placeholders. Each now has its ICU 68.2 mangled name, and `compute_nid(name)` equals the old NID.

**Still throwing: norm16 encoding.** `getNorm16`, `getRawNorm16`, `hangulLVT` and `getCanonValue` keep their stubs.
- ICU 76 moved to norm16 format 5 ([78.1 normalizer2impl.h](https://github.com/unicode-org/icu/blob/049e0d6a420629ac7db77256987d083a563287b5/icu4c/source/common/normalizer2impl.h#L1046-L1060)). It adds the MaybeNo range at `minMaybeNo` and moves the MaybeYes data from `maybeYesCompositions` to the end of `extraData`.
- Guest code compiled against ICU 68's inline predicates would misread 78.1's raw values. `hangulLVT` is one such threshold.
- `getCanonValue` packs `CANON_*` flags with an index into the private `canonStartSets`, and that index depends on the data version.

The semantic queries are unaffected: the new maybeNo branches in 78.1 are reached only by 12 characters added in Unicode 16. The bundled data is Unicode 17, while ICU 68 used Unicode 13.

**Private members.** Ten of the range queries are private in ICU 78.1. They are reached through the explicit-instantiation member-pointer idiom: standard C++, with no `#define private`. The project hasn't used this before, so reviewers may prefer re-implementing the 68.2 bodies instead.

**Debt.** The fragment `docs/dev/debt/changes/feat-icu-normalizer2impl-queries.md` records the gaps. The "[Older callable exports]" placeholder count in `libSceIcu.md` is left to the naming PR: the pending fragment `feat-icu-ulist.md` already changes that entry, and `debt_fold` refuses two changes to one entry.

`tools/progress.py --compare` (main 4a7fd1c405 → this branch): +41 implemented and 23 placeholders removed; libSceIcu goes from 409/2766 to 450/2766. Of the 45 implemented exports, progress.py counts 4 as todo, because each keeps a documented `NotImplemented` path:
- `getInstance`, for a package or a data name that can't be loaded;
- the three FilteredNormalizer2 queries, for a normalizer that isn't filtered.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Runtime results below were recorded during development. The filing review did not rerun the full build.

Linux x86-64, Release.
- `ctest --test-dir build -R 'icu|public_headers'`: 178/178 pass. The new tests are:
  - `guest_icu_normalizer2impl_static`: every norm16 value;
  - `guest_icu_normalizer2_impl_queries`: all 11172 Hangul syllables, plus ccc, FCD16 and the inert predicates on NFC and NFKC;
  - `guest_icu_normalizer2_impl_spans`: factories, filtered queries, boundaries, quick checks and FCD cursors.
- `tools/check_conventions.py` and `tools/debt_fold.py --check` pass.
- Independent reviews of the code point and span parts found no bugs, and their fixes are included.
- Overlap: From a `tools/pr_overlap.py --branch` run against upstream `main` 4a7fd1c405: the "Same exports" hits come only from #14144, #14340 and #14443. Those are stale (10,509 commits behind `main`, conflicting with it) and their trees still hold the same placeholders as throwing stubs, so they are base-diff artifacts, not implementations. 15 to 25 PRs could not be compared by the script because they conflict with `main`; a subsequent manual comparison of their removed stubs found no shared removals with these ICU topics. The CMake block was moved the same way. A remaining adjacent stub-deletion conflict with #24363 in `LegacyExports.cpp`/`.hpp` touches different functions. These four ICU topics (Char16Ptr/StringPiece, Hashtable, ResourceTracer/uprv_free and Normalizer2Impl queries) touch neighbouring lines of the same files, so whichever merges later needs a trivial rebase.
- Not compared with a console module.

Filing review confirmed that source commit `affb61695cd995dd5e1f474309b7315f2c34cb14` moves the two remaining CMake test blocks without changing their lines. The filing branch additionally restores the ICU notice and pinned source link in `Hangul.cpp` and documents eager guest-range copying in the debt fragment. All 45 new definitions have one matching public declaration, and the new headers are reachable from the umbrella.

### Checklist
<!-- Rules behind each item: https://github.com/boykopovar/AnyPS5/blob/main/CONTRIBUTING.md -->
- [x] Based on current `main`; no other open PR implements the same functions
- [x] One topic per PR; follow-ups go in a new PR
- [x] No comments in code except [technical debt](https://github.com/boykopovar/AnyPS5/blob/main/docs/dev/CONVENTIONS.md) and the licence notice of code adapted from upstream (see AGENTS.md)
- [x] Unimplemented paths throw (`NotImplemented_nid_no_patch`); silent stubs are listed under Silent stubs in their library's [technical debt](https://github.com/boykopovar/AnyPS5/tree/main/docs/dev/debt) file
- [x] No notes, investigation `.md` files or images added to the repository (attach them to this PR)
- [x] New third-party code is a submodule built from source
- [x] Generic behaviour, not specific to one title
- [x] Depends on: none
- [x] Fixes: none
- [x] Unblocks: none
- [x] GPUs tested: n/a
- [x] AI-assisted: yes

<sub>Written with Claude Opus 5.5 (Claude Code).</sub>

Signed-off-by: Arnav Bule <94260402+GODOSTROYER@users.noreply.github.com>
