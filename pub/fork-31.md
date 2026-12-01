### What

Stacked on #28549 (`chore(libSceIcu): name 154 placeholder exports`): this branch carries that PR's commit unchanged, and this PR's own change is the last commit. Review and merge #28549 first.

Renames 59 more `sceIcuLegacyUnknown_*` placeholders in `LegacyExports.cpp` to the ICU 68 functions their NIDs hash to. They become named stubs and still throw. Each rename changes the function line, drops its `APS5_EXPORT` alias, and renames its declaration, the same way #28549 does.

How the names were found:
- Every ICU 68.2 (`release-68-2`) `common`, `i18n` and `io` source, plus a TU of explicit `std::string` instantiations, was compiled with clang 18 for `x86_64-sie-ps5`.
- Build settings: `U_EXPORT` as `__declspec(dllexport)`, RTTI on, and libc++ 19 headers with an overlay that puts the standard library in the `std::__sce_v2` namespace.
- Every symbol `llvm-nm` reports, with its ctor and dtor variants, was hashed with `compute_nid`.
- `dllexport` on a class emits its implicit and inline members, and that is what the earlier `g++ -fkeep-inline-functions` pass missed.

What matched:
- 397 of the 401 placeholders left after #28549 and the four other ICU PRs from the same author (Char16Ptr/StringPiece, Hashtable, ResourceTracer/`uprv_free` as #28552, and the Normalizer2Impl queries) match. None of the 397 involves a `std` type.
- The 59 renamed here are implicit copy constructors and assignments, base-object constructors and destructors, and inline members such as `UnicodeString::pinIndices`, `UStringSet::getStringAt` and `ParsePosition::getIndex`.

Left alone:
- 338 matches whose lines sit next to lines edited by open upstream PRs or by those four ICU PRs. Renaming them added conflict hunks.
- 4 placeholders that match nothing: `6Y1aFRqHq7I`, `CMpktp-bRAE`, `J7Cw18z9W+g` and `VacWecpGrvc`.

Count of placeholders left: 441 after this PR and #28549; 342 once the four other ICU PRs also merge. The "Older callable exports" count changes by editing the pending `feat-icu-ulist.md` fragment line that #28549 already edits (500 to 441), so no second fragment changes that entry. The method, and how the 441 that are left divide (99 left to open pull requests, 338 that match but adjoin edits of open pull requests, 4 that match nothing), are a new entry in this PR's own fragment, `chore-icu-name-placeholders-sce-v2.md`.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Results below were recorded during development; the full build was not rerun after the final rebase.

Linux x86-64 (Ubuntu 24.04, GCC), Release:
- `libSceIcu.prx` builds on #28549's commit and on this commit, and the exported NID sets are identical (2824 NIDs, from `readelf --dyn-syms`). All 59 renamed NIDs are still exported.
- `public_headers` passes (65 tests).
- `check_conventions.py` and `debt_fold.py --check` pass, also at the final commit, where `test_public_headers.py --audit-only` passes too.
- Every rename satisfies `compute_nid(symbol) == NID`, and no renamed symbol is defined anywhere else under `core/libs` on `main`, #28549 or the four other ICU PRs.

Merge tests (`git merge-tree --write-tree`, compared with #28549 merged with the same PR):
- No added conflict hunks against the four other ICU PRs, or the 26 live open upstream PRs that touch `LegacyExports.cpp`/`.hpp`.
- One exception found in a later check: #26156 deletes the `ucnv_cbToUWriteSub` declaration in `include/LegacyExports.hpp`, on the line below the placeholder renamed here to `DictionaryMatcher::operator=`. Whichever lands second rebases that line.
- As with #28549, the three stale PRs #14144, #14340 and #14443 are the exception. They already fail to merge with `main`, sit about 9,550 commits behind, and would gain 19–29 hunks. Honouring them too would leave 11 renames.

`tools/pr_overlap.py` could not reach the GitHub API here; it will be run before marking this ready. Instead, every open upstream PR head was diffed against its merge base.

### Checklist
<!-- Rules behind each item: https://github.com/boykopovar/AnyPS5/blob/main/CONTRIBUTING.md -->
- [x] Based on current `main`; no other open PR implements the same functions
- [x] One topic per PR; follow-ups go in a new PR
- [x] No comments in code except [technical debt](https://github.com/boykopovar/AnyPS5/blob/main/docs/dev/CONVENTIONS.md) and the licence notice of code adapted from upstream (see AGENTS.md)
- [x] Unimplemented paths throw (`NotImplemented_nid_no_patch`); silent stubs are listed under Silent stubs in their library's [technical debt](https://github.com/boykopovar/AnyPS5/tree/main/docs/dev/debt) file
- [x] No notes, investigation `.md` files or images added to the repository (attach them to this PR)
- [x] New third-party code is a submodule built from source
- [x] Generic behaviour, not specific to one title
- [x] Depends on: #28549
- [x] Fixes: none
- [x] Unblocks: none
- [x] GPUs tested: n/a
- [x] AI-assisted: yes

<sub>Written with Claude Opus 5.5 (Claude Code).</sub>

Signed-off-by: Arnav Bule <94260402+GODOSTROYER@users.noreply.github.com>
