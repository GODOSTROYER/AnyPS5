### What
<!-- New tool or workflow change? Say who uses it and for what task. Give one example with the input, steps and result in Tested. -->
Reading a file from `app0.zar` on a fiber with a 64 KiB stack writes below that stack, into whatever guest memory is there.

`fopen` and a file mapping (`mmap`) of an archived file both copy it out through `AppArchiveMaterialize`, which kept a 64 KiB copy buffer in its own frame. A fiber whose context is 64 KiB or larger runs on the buffer the title passed, so on a 64 KiB fiber the two calls needed about 69 KiB and wrote about 3.5 KiB below it. A title would see silent corruption of its own memory, or a crash.

The buffer is now allocated. If that allocation fails, the mapping returns `ENOMEM`, as it already does for `bad_alloc`, and `fopen` lets the exception propagate, as it already does for the other failures of this copy.

This needs the title's files in `app0.zar` and a 64 KiB fiber that makes one of these calls. I have no trace of a title doing both, so I'm not claiming that one was affected. It removes one oversized frame and does not close the "Fiber stacks" entry in the libSceFiber debt file: a title whose other host calls need more than is left of a large context is still not covered.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Linux x86-64, GCC 13, Release build, `main` at 41bdba9fe8d.

The new test runs each call on a 64 KiB fiber, compares the contents it read, and checks a filled 256 KiB area below the context.

`ctest --test-dir build -R "app_archive|apr_archive|^fiber"`

- `main` with the new test: 12 of 14 pass. The two new tests fail:
  - `fopen wrote as far as 3560 bytes below a 65536-byte fiber context`
  - `mmap wrote as far as 3576 bytes below a 65536-byte fiber context`
- This change: 14 of 14 pass. The new tests also passed 30 times in a row (`--repeat until-fail:30`).
- Stack used, measured separately: `fopen`, `fread` and `fclose` 69032 bytes on `main`, 7128 now; `mmap` 69080 bytes on `main`, 7032 now.
- Making the new allocation fail: `mmap` returns `ENOMEM`, `fopen` throws `std::bad_alloc`, and no descriptor is leaked.
- AddressSanitizer build (`-DANYPS5_ENABLE_ASAN=ON`, `ASAN_OPTIONS=detect_leaks=0` as in the Sanitizers workflow): the two new tests and the four `guest_app_archive_*` tests pass. UBSan was not run.

Windows: the changed file and the test pass a MinGW syntax check; nothing was run there. Not run: macOS, a console, a title.

`tools/pr_overlap.py --branch`, 24 Dec 2026, on `8937175b70` with `main` at `41bdba9fe8`: no overlap with the 872 open PRs.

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
