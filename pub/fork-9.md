### What
Implements 26 libSceIcu exports: the ICU 68.2 inline members of `icu_68::Hashtable` ([hash.h](https://github.com/unicode-org/icu/blob/84e1f26ea77152936e70d53178a816dbfbf69989/icu4c/source/common/hash.h)). They were unnamed `sceIcuLegacyUnknown_<NID>` placeholders in `LegacyExports.cpp`. Each now has its real mangled name, and `tools/nid_names.py` `compute_nid` of that name equals the placeholder's NID.
- **Exports:**
  - constructors: `()`, `(UErrorCode&)`, `(UBool, UErrorCode&)`, `(UBool, int32_t, UErrorCode&)` and `(keyComp, valueComp, UErrorCode&)`, C1 and C2 of each;
  - destructors D1 and D2;
  - `init`, `initSize`, `count`, `equals`, `find`, `get`, `geti`, `nextElement`, `remove`, `removei`, `removeAll`, `setKeyComparator`, `setValueComparator` and `setValueDeleter`.
- **Implementation:** they live in the new `HashtableObject.cpp`, named so it does not collide with the existing `HashTable.cpp` on case-insensitive file systems. Each forwards to main's existing `uhash_*` exports over ICU 68's `{UHashtable* hash; UHashtable hashObj;}` layout, pinned with `static_assert` against main's `UHashtable` model.
- **Keys:** keys are guest `UnicodeString`s. The `UBool` constructors pick the caseless or case-sensitive hash and compare functions from `UnicodeStringHash.cpp`, as `hash.h` does.
- **Key deleter:** as in ICU 68.2, every constructor sets the key deleter to the existing `uprv_deleteUObject`. The destructors and `remove`/`removei`/`removeAll` therefore call each key's guest deleting destructor through that existing export; no new vtable code is added.
- **Error handling:** a null object, or one that is not writable for its whole 88 bytes, throws before `uhash_init` touches it.
- **Still throwing:** `put` and `puti`. They create a guest `UnicodeString`, which is #21959's foundation.
- **LegacyExports:** in `LegacyExports.cpp` and `include/LegacyExports.hpp` the placeholders are only deleted.
- **Debt count left as is:** the "Older callable exports" placeholder count in `docs/dev/debt/libSceIcu.md` is left for the separate naming PR that owns it.

`tools/progress.py --module libSceIcu`: 409 done / 2357 todo on `main`, 435 / 2331 here.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Results below were recorded during development; the full build was not rerun after the final rebase.

Linux x86-64, Release.
- `ctest --test-dir build -R icu`: 111/111 passed.
- The new `guest_icu_hashtable_object` test covers:
  - every constructor, plus `init`/`initSize` (hasher, comparators, key deleter, prime size);
  - case-sensitive and caseless tables (including "Straße"/"STRASSE");
  - `get`/`geti`/`find`, `nextElement` iteration and rehash growth;
  - removal paths calling the key deleter, the value deleter, and `equals`;
  - failure status on entry, allocation failure, and null and unwritable objects;
  - leak tracking through `u_setMemoryFunctions`.
- `tools/check_conventions.py` and `tools/debt_fold.py --check` pass.
- Not compared with a console module.
- From a `tools/pr_overlap.py --branch` run against upstream `main` 4a7fd1c405: the "Same exports" hits come only from #14144, #14340 and #14443. Those are stale (10,509 commits behind `main`, conflicting with it) and their trees still hold the same placeholders as throwing stubs, so they are base-diff artifacts, not implementations. 15 to 25 PRs could not be compared by the script because they conflict with `main`; a subsequent manual comparison of their removed stubs found no shared removals with these ICU topics. The CMake block is placed so that there are no `CMakeLists.txt` conflicts with the 15 PRs that append to the file's end. The Hashtable and Normalizer2Impl queries topics touch neighbouring lines of the same files as the other ICU topics (Char16Ptr/StringPiece and ResourceTracer/uprv_free do not conflict with each other), so whichever merges later needs a trivial rebase.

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
