### What
Renames 154 `sceIcuLegacyUnknown_*` placeholders in `LegacyExports.cpp` to the ICU 68 functions their NIDs hash to. They become named stubs and still throw. Each rename changes the function line, drops its `APS5_EXPORT` alias, and renames its declaration.

The names come from compiling the ICU 68.2 headers (public, `common`, `i18n`, `io`) with `g++ -fkeep-inline-functions -O0` and hashing the emitted symbols. That matches 540 of the 654 placeholders; the console build appears to export out-of-line copies of ICU's inline functions. Every rename was re-checked with `compute_nid(symbol) == NID`.

Left alone:
- 125 named placeholders that open PRs claim, or that the related PRs implement or rename: the Char16Ptr/StringPiece PR (33), the Hashtable PR (26), the ResourceTracer/uprv_free PR (17) and the Normalizer2Impl queries PR (23, covering its statics, code point and boundary chunks).
- 261 named placeholders whose lines sit next to lines edited by open upstream PRs or by those related PRs. Renaming them caused merge conflicts, 178 hunks against upstream #21959 alone, so they're left for after those land.
- 114 placeholders that match no ICU 68.2 name.

Count of placeholders left:
- after this PR alone: 500;
- after those four PRs and this PR all merge: 401.

The "Older callable exports" count is updated by editing the pending `feat-icu-ulist.md` fragment in place, since `debt_fold.py` refuses two fragments changing one entry. The naming method is a new entry in this PR's own fragment.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Runtime results below were recorded during development. The filing review did not rerun the full build.

Linux x86-64 (Ubuntu 24.04, GCC), Release:
- `libSceIcu` builds, and its exported NID set is identical before and after, compared as the set of NID-named symbols that `readelf` lists in the built `.prx`.
- `public_headers` passes (65 tests).
- `progress.py --module libSceIcu` is unchanged at 409/2766, because the renamed stubs still throw.

Merge tests (`git merge-tree --write-tree`):
- Merges cleanly with the Char16Ptr/StringPiece, Hashtable, ResourceTracer/uprv_free and Normalizer2Impl queries PRs.
- Against the 35 open upstream PRs touching `LegacyExports.cpp`, it adds conflicts only with #14144, #14340 and #14443 compared with main. Those already conflict with main in 82–181 hunks, sitting 10,502 commits behind, and they only move the affected lines.

Overlap: `tools/pr_overlap.py --branch` on upstream `main` 4a7fd1c405: the "Same exports" hits come only from #14144, #14340 and #14443. Those are stale (10,509 commits behind `main`, conflicting with it) and their trees still hold the same placeholders as throwing stubs, so they are base-diff artifacts, not implementations. 15 to 25 PRs could not be compared because they conflict with `main`. There are no other conflicts.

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
