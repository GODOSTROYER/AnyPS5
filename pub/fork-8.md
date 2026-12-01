### What
Implements 33 libSceIcu exports: the ICU 68.2 inline members of `icu_68::Char16Ptr` and `icu_68::ConstChar16Ptr`, and 13 inline members of `icu_68::StringPiece`. The other two inline StringPiece members, `empty()` and `remove_suffix(int)`, stay placeholders here. They were unnamed `sceIcuLegacyUnknown_<NID>` placeholders in `LegacyExports.cpp`. Each now has its real mangled name, and `tools/nid_names.py` `compute_nid` of that name equals the placeholder's NID, including each C1/C2 and D1/D2 pair.
- `Char16Ptr.cpp`: the `char16_t*`, `uint16_t*` and `nullptr_t` constructors, `get()`, the conversion operators and the destructors of both pointer wrappers.
  - The PS5 build is clang, so `U_ALIASING_BARRIER` applies and the object is a single 8-byte pointer, pinned with `static_assert`.
  - The destructors touch no memory, as in ICU 68.
- `StringPieceInline.cpp`: the default, `(const char*, int32_t)` and `nullptr_t` constructors, `clear`, `set`, `data`, `length`, `size`, `remove_prefix` and `substr`.
  - Each follows [stringpiece.h](https://github.com/unicode-org/icu/blob/84e1f26ea77152936e70d53178a816dbfbf69989/icu4c/source/common/unicode/stringpiece.h) for every input: lengths are stored unvalidated; `remove_prefix` ignores a negative count and clamps to the length; `substr` clamps as `StringPiece(const StringPiece&, int32_t, int32_t)` does.
  - `substr` returns the 16-byte struct by value in RAX:RDX.
- Guest objects are read and written only through `GuestCopyIn`/`GuestCopyOut` over their 12 field bytes, as in the existing `StringPiece.cpp`. Paths that access object fields throw for a null or unreadable `this`; destructors and negative `remove_prefix` return without accessing it.
- In `LegacyExports.cpp` and `include/LegacyExports.hpp` the placeholders are only deleted, because many open PRs touch that file.
- Not changed: the "Older callable exports" entry in `docs/dev/debt/libSceIcu.md` still counts 654 placeholders, and 621 remain after this PR. A separate naming PR owns that entry, and `feat-icu-ulist.md` already changes it, so it is left for that PR to update.

`tools/progress.py --module libSceIcu`: 409 done / 2357 todo on `main`, 442 / 2324 here.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Runtime results below were recorded during development. The filing review did not rerun the full build.

Linux x86-64, Release. The new `guest_icu_char16ptr_string_piece_inline` test calls all 33 exports. It covers `nullptr` objects and constructors; lengths -1, `INT32_MAX` and `INT32_MIN`; negative, too-large and npos arguments to `remove_prefix` and `substr`; and that padding is left untouched. `ctest --test-dir build -R icu`: 111/111 passed. `tools/check_conventions.py` and `tools/debt_fold.py --check` pass. Not compared with a console module. From a `tools/pr_overlap.py --branch` run against upstream `main` 4a7fd1c405: the "Same exports" hits come only from #14144, #14340 and #14443. Those are stale (10,509 commits behind `main`, conflicting with it) and their trees still hold the same placeholders as throwing stubs, so they are base-diff artifacts, not implementations. 15 to 25 PRs could not be compared by the script because they conflict with `main`; a subsequent manual comparison of their removed stubs found no shared removals with these ICU topics. Adjacent stub-deletion conflicts with #17297, #23900, #26378 and #28425 in `LegacyExports.cpp`/`.hpp`, plus #25524 at `CMakeLists.txt` L16-17. All touch different functions. These four ICU topics (Char16Ptr/StringPiece, Hashtable, ResourceTracer/uprv_free and Normalizer2Impl queries) touch neighbouring lines of the same files, so whichever merges later needs a trivial rebase.

Filing review corrected the missing `Char16Ptr.hpp` umbrella include. A targeted audit using the repository's public-header parser verifies all 33 new exports have one header declaration in the inspected source set and both added headers are directly included. The original umbrella misses 20 declarations; the corrected umbrella misses none. This was a targeted declaration/reachability audit, not a full repository audit, compilation or runtime rerun.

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
