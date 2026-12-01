### What
- `sceAudiodecDecodeWithPriority` makes the 13.42 checks of the module's shared decode routine on the module context, then decodes through the `sceAudiodecDecode` this module shares with libSceAudiodec. The module's own `sceAudiodecDecode` reaches the same routine with priority 40 ([#19399 reading](https://github.com/boykopovar/AnyPS5/issues/19399#issuecomment-6848182372)). The priority is validated but schedules nothing.
- `sceAudiodecTerminate` follows the same reading. It destroys the rwlock at `(context + 0xF) & ~7` without testing the result. It then finalizes the Ajmi id at +0 (`BD002VBfhuE`, `sceAjmiFinalize`) and returns a negative result; otherwise it finalizes the Ajm id at +4 and returns that result. Each finalize retries on `0x80931007`.
- The null-context path is unchanged from `main` (returns 0, as merged in 1ddb720381). Its debt entry now drops the sentence saying a non-null context throws.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Runtime results below were recorded during development. The filing review did not rerun the full build.

Linux x86-64 (Ubuntu 24.04, GCC), Release: `guest_audiodec_native`, `guest_audiodec_ajm_context` and `guest_audiodec_ajm_context_pointer` pass. New checks:
- Two MP3 decoders decode the same two frames through `sceAudiodecDecode` and `sceAudiodecDecodeWithPriority`, and the return value, consumed bytes, PCM size, PCM and stream info are identical. A mutation that sends the wrong handle fails this check.
- Out-of-range priority is rejected before decoding, and an unknown handle returns `0x807F000F`.
- Terminate destroys the lock, writes nothing else, returns `0x807F0002` for an unreadable context, and still returns before any service call on null.

Only Terminate's success path is exercised, because the host Ajm and Ajmi finalize calls always return 0. `progress.py --module libSceAudiodec.native`: 6/16 → 8/16; it counts both exports as implemented.

Overlap: `tools/pr_overlap.py --branch` against all 2,395 open upstream PRs, with upstream `main` at 4a7fd1c405, exit 0, no overlap with any open pull request.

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
