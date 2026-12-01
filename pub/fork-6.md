### What
The 15 literal-NID exports of libSceOpusDec are the SHA-1 NIDs of the multistream API (checked with `tools/nid_names.py` `compute_nid`). This names them `sceOpusMultistreamDec{Initialize, Terminate, GetSize, Create, CreateEx, Decode, DecodeFloat, DecodeWithPriority, DecodeFloatWithPriority, DecodeWithPriorityAndTimeout, DecodeFloatWithPriorityAndTimeout, Destroy, Cancel, Ctl, GetAjmContext}`, removes the literal aliases, shares their existing 13.42 argument checks, and implements `sceOpusMultistreamDecInitialize` on the single-stream context table.

Create and CreateEx still throw past their checks. `main` does not establish which argument holds the channel mapping: the 13.42 checks never read rcx (Create) or r8 (CreateEx), and single-stream `sceOpusDecCreate` is itself unimplemented on `main`. So no multistream decoder is created, and Decode, Destroy, Ctl and Cancel have no state to act on. Terminate has no parameter reading at all, so it keeps throwing. The gap is in the debt fragment, with `Closes when:`.

Open PR #25121 edits `sceOpusDecCreate` and the same debt entry; this PR doesn't touch that function, so whichever lands second needs a small rebase.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Runtime results below were recorded during development. The filing review did not rerun the full build.

Linux x86-64 (Ubuntu 24.04, GCC), Release: `guest_opus_dec`, `guest_opus_dec_variants`, `guest_opus_dec_ctl`, `guest_opus_dec_argument_checks` and `public_headers` pass. Every argument-check assertion moved to the new names. New checks: multistream Initialize null context, two distinct contexts, and those contexts terminating. `progress.py --module libSceOpusDec`: 13/30 → 14/30.

Overlap: `tools/pr_overlap.py --branch` against all 2,395 open upstream PRs, with upstream `main` at 4a7fd1c405, exit 0: no other open pull request implements these functions; open #25121 edits the same debt entry, so whichever lands second updates its fragment selector.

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
