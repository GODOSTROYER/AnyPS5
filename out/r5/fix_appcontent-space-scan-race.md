### What
<!-- New tool or workflow change? Say who uses it and for what task. Give one example with the input, steps and result in Tested. -->

`sceAppContentDownloadDataGetAvailableSpaceKb` ended the title with an unhandled C++ exception when another thread removed or replaced a file or folder in the download data while the query was adding up file sizes.

It walked the folder with the throwing `std::filesystem` calls, so anything that disappeared between being listed and being measured threw `filesystem_error` out of the export.

The query now skips an entry that is gone or has changed between file and folder, and keeps counting everything else. Real host errors (for example access denied) still throw. Results, symbolic link handling and `errno` are the same as before when nothing changes during the query.

The race was found by reading and reproduced with a test program. The debt file records that PPSA15246 calls this function on `/download0`, but no title has been seen to crash here. A title is affected only if it changes download files on one thread while asking for the free space on another.

`SetDownloadDataUsageEntryHookForTest_nid_no_patch` is a test hook, like the free-space one in `libSceSaveData.native`. It lets the test remove an entry at a fixed point.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->

Ubuntu 24.04 x86-64, GCC 13.3, Release build.

- `ctest --test-dir build -R guest_appcontent`: 12 of 12 pass, including the new `guest_appcontent_download_usage`. The 11 existing tests also pass with `main`'s library.
- `guest_appcontent_download_usage` removes or replaces files and folders at fixed points in the scan and checks the exact result. It passed 50 of 50 runs. With `main`'s loop plus only the hook, it failed 20 of 20 runs: `removed file 0: the query threw filesystem error: cannot get file size: No such file or directory`.
- A test program with a second thread changing `/download0` through `sceKernelOpen`, `sceKernelRename`, `sceKernelUnlink` and `sceKernelRmdir`: unmodified `main` aborted (exit 134) in all three modes (rename, delete, folder removal). With this change each mode ran 8 s and at least 683 queries without an exception.
- 4,000 files, 400 folders and 200 links with nothing changing: `main` and this change report the same usage.
- The new test and the library, built with ASan and UBSan: no reports.

Not run: Windows (both changed sources only pass a MinGW `-fsyntax-only` check), macOS, a console, a title. On Windows, a file whose deletion is still pending may report access denied, which would still throw; this is not reproduced and is recorded in the debt fragment.

`tools/pr_overlap.py --branch`, 24 Dec 2026, on `c46f38a04b` with `main` at `8208ad24b5`, 867 open PRs: no line conflicts and no shared exports. It could not compare #31716, which conflicts with `main` itself. I checked it by hand: it edits the same function for a different problem (missing title metadata in the quota lines), does not touch the file scan, and has the same single conflict with or without this change.

### Checklist
<!-- Rules behind each item: https://github.com/boykopovar/AnyPS5/blob/main/CONTRIBUTING.md -->
- [x] Based on current `main`; no other open PR implements the same functions
- [x] One topic per PR; follow-ups go in a new PR
- [x] No comments in code except [technical debt](https://github.com/boykopovar/AnyPS5/blob/main/docs/dev/CONVENTIONS.md) and the licence notice of code adapted from upstream (see AGENTS.md)
- [x] Unimplemented paths throw (`NotImplemented_nid_no_patch`); silent stubs are listed under Silent stubs in their library's [technical debt](https://github.com/boykopovar/AnyPS5/tree/main/docs/dev/debt) file
- [x] No notes, investigation `.md` files or images added to the repository (attach them to this PR)
- [x] New third-party code is a submodule built from source
- [x] Generic behaviour, not specific to one title
- [x] Depends on: none <!-- #PR, or none -->
- [x] Fixes: none <!-- issue it closes as Fixes #N, or none -->
- [x] Unblocks: none <!-- title ID and Game bring-up discussion, e.g. PPSA01325 #3232, or none -->
- [x] GPUs tested: n/a <!-- for AGC, shader recompiler or VideoOut changes: vendor, model, driver and OS of each GPU the GPU tests ran on; otherwise n/a -->
- [x] AI-assisted: yes <!-- yes / no -->

<sub>Written with Claude Opus 5.6 (Claude Code).</sub>

Signed-off-by: Arnav Bule <94260402+GODOSTROYER@users.noreply.github.com>
