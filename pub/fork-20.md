### What
Implements 11 libSceLibcInternal locale, facet and filesystem exports, mostly in new files, and deletes their stubs.

- **`numpunct<char>` duplicates (5):** `_Init` and the `(const _Locinfo&, size_t, bool)`, `(size_t)` ×2 and `(const char*, size_t, bool)` constructors forward to libc's `numpunct<char>` implementation of the same names, so they share its gaps.
- **`num_put<wchar_t>(size_t)` C1/C2 (2):** set the vtable and reference count as the existing `_Locinfo` constructor does. Dinkumware's `_Init` is empty for `num_put`.
- **`filesystem::_Equivalent` (1):** Dinkumware's -1/0/1 contract ([crt.vc12 `filesys.h`](https://github.com/ganboing/crt.vc12/blob/f1d47126bf13d1c9dccaa6c53b72217fd0474968/src/filesys.h#L432-L521)): -1 when neither name resolves, 0 when one does not or they differ, 1 for the same file. File identity is `stat`'s device and inode, following symbolic links. Unlike the cited Windows code, two names of one directory give 1. The debt records this, and that the 32-bit guest inode makes distinct files whose inodes agree in their low 32 bits compare equal.
- **`std::locale::_Setgloballocale` (1):** stores the pointer as given, null included, as Dinkumware's [`locale0.cpp`](https://github.com/ganboing/crt.vc12/blob/f1d47126bf13d1c9dccaa6c53b72217fd0474968/src/locale0.cpp#L95-L109) does, through a new libc helper beside `_Getgloballocale`. The debt records two gaps:
  - the exit-time cleanup that version registers is not reproduced;
  - its `locale::_Init` rebuilds the C locale when the global is null, but libc's `_Init` returns the null. After `_Setgloballocale(nullptr)`, a later `std::locale()` gets a null `_Locimp` and a later `std::locale::global` throws `std::runtime_error` instead of installing its argument.
- **Four-size `num_put<char>`/`<wchar_t>::_Fput` (2):** insert the before-point, after-point and trailing zeros where Dinkumware V6.00's four-size `_Fput` in [crt.vc12 `xlocnum`](https://github.com/ganboing/crt.vc12/blob/f1d47126bf13d1c9dccaa6c53b72217fd0474968/src/xlocnum#L1371-L1457) does, then run microsoft/STL's one-size `_Fput` for grouping, fill and adjustment. microsoft/STL never had the four-size form, so crt.vc12 is cited only as evidence for where the zeros go. The Apache-2.0 WITH LLVM-exception notice and pinned link of the microsoft/STL source head `NumFacetExtensions.cpp`, as in `NumGet.cpp`. libc gains two helpers that write narrow characters to a guest output iterator.
  - A field with no decimal point, such as `inf`, is grouped too.
  - The zero is widened with the range `do_widen`, not the single-character one.
  - A buffer with no NUL within `count + 1` bytes, or an unreadable one, throws `std::invalid_argument`; an insert offset beyond the text throws `std::out_of_range`.
  - A locale without `ctype` widens as the classic one; one without `numpunct` uses no grouping and `.`.

Left throwing, with reasons:
- **`codecvt<wchar_t, char>` `do_in`/`do_out`/`do_unshift`/`do_length`:** no reading of Sony's facet. libc's `_Mbrtowc`/`_Wcrtomb` take no `_Cvtvec`, unlike MS STL's, so implementing them would mean guessing the facet layout and conversion state.
- **`_Locimp::_Makeloc`/`_Makewloc`/`_Makexloc`:** they must build every standard old-ABI facet, and several of those constructors are still stubs.
- **`num_get` `_Getffldx`:** the two Dinkumware versions disagree (the older one reads every field as hex), and nothing settles which one the module has.

The `_Printf`/`_Scanf`/`_Putfld` formatted-I/O engine is not in this PR. Neither accepted Dinkumware source contains `xstdio.h`, `xprintf.c` or `xscanf.c`: xtos `Crt/stl` is C++ support code only, and crt.vc12 has the math and conversion files only. Those exports stay as they are, and the existing debt already records them as unverified and throwing.

Debt: the new fragment `feat-libcinternal-locale-leftovers.md` removes the entries of the 11 stubs and adds the Functional entries above. It also edits the pending fragment `fix-libc-current-set.md` in place. Its `_Stat` … `_Current_set2` entry ended with "`_Equivalent` and the three-argument `_Xfilesystem_error` still throw". This PR implements `_Equivalent`. The `_Xfilesystem_error` clause was already stale on `main`: `Wut42WAe7Rw` forwards to libc's two-path filesystem error, which throws `filesystem_error` by design. The edit is in place because `tools/debt_fold.py` refuses two fragments that change the same entry. If `main` folds `fix-libc-current-set.md` before this lands, the rebase hits a modify/delete conflict; it is resolved by moving the shortened entry into this PR's fragment as a `## change`.

`tools/pr_overlap.py` could not reach the GitHub API here; it will be run before marking this ready.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Results below were recorded during development; the full build was not rerun after the final rebase.

Linux x86-64 (Ubuntu 24.04, GCC), Release:
- `ctest -R guest_libc_internal` passes, including the new `guest_libc_internal_locale_leftovers` and `guest_libc_internal_num_facet_extensions`.
- libc's `guest_locale`, `guest_sce_v2_locale`, `guest_sce_v2_locale_basics`, `guest_c_locale_helpers` and `guest_multibyte_locale` pass, as does `public_headers`.
- `numpunct` forwarders are compared field by field against libc.
- `_Setgloballocale` stores a pointer, stores null and restores the original.
- `_Equivalent` is checked with the same path, the same file by another path, a hard link, different files and missing files.
- Four-size `_Fput` with zero counts is compared against libc's one-size formatting. With non-zero counts it is compared against hand-derived outputs: zeros before and after the point and trailing, zeros before the exponent, hexfloat, grouping across inserted zeros and of `inf`, and a wide locale.
- `progress.py --module libSceLibcInternal`: 724/1127 → 735/1127.

Overlap was checked by a merge test against the open upstream PRs that touch these files: no functional overlap (#28312, #27697 and #25573 implement other `numpunct`/`_Locimp` members). New adjacency conflicts are 1–2 hunks each with #24905, #24907, #24911 and #27697, plus a few more with #17746, #25573, #27697 and #24907, which already conflict with `main`.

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
