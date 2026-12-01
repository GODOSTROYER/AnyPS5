### What

Implements the 6 `JSC::CachePayload` exports in libSceNKWebKit (`src/JscCachePayload.cpp`, `include/JscCachePayloadExports.hpp`): `makeEmptyPayload`, `makeMallocPayload(MallocPtr<uint8_t, FastMalloc>&&, size_t)`, `makeMappedPayload(FileSystemImpl::MappedFileData&&)`, the move constructor (C1 and C2) and the destructor (D1). They follow the pinned PS5 WebKit 11.x [CachePayload.cpp](https://github.com/neonmodder123/PS5-WebKit-11.x/blob/80f77e94c63ee7202eec3d4b5b1a021dd89011ba/Source/JavaScriptCore/runtime/CachePayload.cpp#L31-L57) and [CachePayload.h](https://github.com/neonmodder123/PS5-WebKit-11.x/blob/80f77e94c63ee7202eec3d4b5b1a021dd89011ba/Source/JavaScriptCore/runtime/CachePayload.h#L48-L50). The `Derived from` lines above the Apple notice name the `neonmodder123/PS5-WebKit-11.x` repository before the pinned path, as the other notices taken from the 11.x pin do.

- **Layout:** `m_data` is `std::variant<MappedFileData, std::pair<MallocPtr<uint8_t, VMMalloc>, size_t>>`.
  - `VMMalloc` is `FastMalloc` here, as the exported mangled name confirms.
  - The libc++ layout is pinned with `static_assert`: 16-byte union, index at offset 16, 24 bytes in total. Only the index's low byte is read, so libc++ ABI v1 and v2 index widths both work.
- **Move constructor:** it follows the source rather than `std::variant`'s own move. It default-constructs, move-assigns, then resets the source to `{nullptr, 0}`, so a moved-from payload is always an empty malloc payload.
- **Releasing memory:**
  - Mapped payloads are released only through the existing `FileSystemImpl::MappedFileData` destructor.
  - Malloc payloads are released through the existing `WTF::fastFree`.
  - Null pointers and an unknown variant index throw `std::invalid_argument` before any state changes.
- **Other files:** in `Export.cpp` and `include/InventoryExports.hpp` the stubs are only deleted. `include/JscExports.hpp` includes the new header, and the new test links libkernel for `mmap` and `mincore`.
- **Debt:** `docs/dev/debt/changes/feat-nkwebkit-jsc-cachepayload.md` adds a Functional entry for the layout assumptions and removes the six NID rows.
- **Left out of this PR, still throwing:**
  - The 6 `WTF::Collator` exports: the bundled ICU builds no collation code or data, so there is no `ucol_*` or UCA/tailoring data to build on, and libSceIcu's guest `ucol_open`, `ucol_strcoll` and `ucol_close` are stubs. This needs ICU collation sources and data added to the build first.
  - `createIterator`, `wordBreakIterator`, `sentenceBreakIterator`, `NonSharedCharacterBreakIterator` (C1/C2/D1/D2) and `isWordTextBreak`: they hand out or consume a `UBreakIterator*` / `UCharIterator` that the guest uses only through libSceIcu `ubrk_*` / `uiter_*`, which are still stubs (`ubrk_open`, `ubrk_setText`, `ubrk_setUText`, `ubrk_getRuleStatus`, `ubrk_close`, `uiter_setString`).
  - `TextBreakIteratorCache::singleton`: its inline `Vector<TextBreakIterator, 2>` layout used by guest code is not pinned.

`tools/progress.py --module libSceNKWebKit`: 4421 done / 6832 todo on `main` 4a7fd1c405, 4427 / 6826 here.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Results below were recorded during development; the full build was not rerun after the final rebase.

Linux x86-64, Release.
- The new `nkwebkit_jsccachepayload` test covers:
  - the empty, malloc and mapped payloads, and C1 and C2;
  - the moved-from state;
  - a mapping that survives destroying the moved-from payload and is unmapped after the owner's D1, checked with `mincore`;
  - a valueless source and an invalid index;
  - null-pointer throws.
- `ctest --test-dir build -R '(nkwebkit|webcore|wtf)'`: 344/344 passed.
- `tools/check_conventions.py` and `tools/debt_fold.py --check` pass.
- The last change only renames the two `Derived from` lines in `JscCachePayload.cpp`.
- Not compared with a console module.
- `tools/pr_overlap.py` could not reach the GitHub API here; it will be run before marking this ready. Overlap was checked instead by scanning the stubs removed in every open pull request's `refs/pull/*/merge` diff; none removes these exports.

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
