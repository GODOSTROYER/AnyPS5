### What
Implements 17 libSceIcu exports (chunk A5, plus the twelfth `ResourceTracer` constructor `C1ERKS0_i`, NID `DpmBNFoQ+DA`, which #14443 only moves) that were placeholders, in new files, and removes the stubs from `LegacyExports.cpp`.

**`icu_68::ResourceTracer` (12 constructors, `trace`, `maybeTrace`, `traceOpen`), in `ResourceTracer.cpp`:** these are no-ops, as in ICU 68.2's [`restrace.h`](https://github.com/unicode-org/icu/blob/84e1f26ea77152936e70d53178a816dbfbf69989/icu4c/source/common/restrace.h) with `U_ENABLE_TRACING` off. The exported NIDs hash to the constructors taking `const void*`, which only the tracing-off branch declares; the tracing branch takes `const UResourceBundle*`. That the console was built this way is inferred, and recorded in debt.

**`uprv_free`, in `UprvFree.cpp`:** (the stale debt sentence saying `uprv_free` isn't exported is corrected) releases through main's `uprv_malloc`/`uprv_realloc` path (`IcuReleaseMemory_nid_no_patch`), as ICU 68.2's `cmemory.cpp` does. The zero-length block is kept; anything else, NULL included, goes to the `u_setMemoryFunctions` free or to the guest heap.

**`utrie_swap`, in `DataSwap.cpp`:** goes through the existing guest `UDataSwapper` bridge to the bundled ICU's `utrie_swap`. Its body differs from ICU 68.2's `utrie_swap.cpp` only in spelling (`nullptr`, a cast), and the `utrie.h` constants and `UTrieHeader` are identical. It sits next to the other swappers rather than in a new file, because the bridge is file-local.

Related: the Char16Ptr/StringPiece, Hashtable and Normalizer2Impl queries PRs and the placeholder-names PR (`chore/icu-name-placeholders`). This branch merges cleanly with the Char16Ptr/StringPiece and placeholder-names PRs. Deleting stubs next to their edits gives 4 conflict hunks with the Hashtable PR and 4 with the Normalizer2Impl queries PR.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Runtime results below were recorded during development. The filing review did not rerun the full build.

Linux x86-64 (Ubuntu 24.04, GCC), Release. `guest_icu_resource_tracer` (new), `guest_icu_data_swap` and `guest_icu_configuration` pass:
- **`utrie_swap`:** output is byte for byte identical to host ICU and has the hand-computed byte order on 16- and 32-bit tries, with and without linear Latin-1, and round-trips. Preflight works, and the short, truncated, bad-signature, short-linear and null-swapper errors are covered.
- **`uprv_free`:** the zero-length block, NULL and normal blocks behave correctly with custom free functions and with the default heap.
- **`ResourceTracer`:** every member runs without writing to its object.

The exported NID set is identical before and after (2843). `public_headers` passes. `progress.py --module libSceIcu`: 409/2766 → 426/2766.

Merge test against the 35 open PRs touching `LegacyExports.cpp`: removing the stubs adds conflict hunks with #21959 (12), #23900, #26452 and #28425 (1 per file each), plus the three stale PRs #14144, #14340 and #14443. `utrie_swap` was placed away from #28425's `utrie2_swap` addition, to avoid a `DataSwap.cpp` conflict.

Overlap: `tools/pr_overlap.py --branch` on upstream `main` 4a7fd1c405: the "Same exports" hits come only from #14144, #14340 and #14443. Those are stale (10,509 commits behind `main`, conflicting with it) and their trees still hold the same placeholders as throwing stubs, so they are base-diff artifacts, not implementations. 15 to 25 PRs could not be compared by the script because they conflict with `main`; a subsequent manual comparison of their removed stubs found no shared removals with these ICU topics. Adjacent stub-deletion conflicts with #23900, #26452 and #28425 touch different functions. These four ICU topics (Char16Ptr/StringPiece, Hashtable, ResourceTracer/uprv_free and Normalizer2Impl queries) touch neighbouring lines of the same files, so whichever merges later needs a trivial rebase.

Filing review added the original ICU copyright notice and pinned source link to `ResourceTracer.cpp`. This changes no executable code. Independent NID and declaration checks match all 17 replacement exports.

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
