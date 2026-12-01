### What
Implements two libSceJsc exports, `Deprecated::ScriptCallArgumentHandler::operator new(size_t)` (`_ZN10Deprecated25ScriptCallArgumentHandlernwEm`) and `operator new[](size_t)` (`_ZN10Deprecated25ScriptCallArgumentHandlernaEm`). They follow the private inline operators in WebKit c55364d53f97 [`Source/JavaScriptCore/bindings/ScriptFunctionCall.h`](https://github.com/WebKit/WebKit/blob/c55364d53f971f63a709976f168d932d558b8909/Source/JavaScriptCore/bindings/ScriptFunctionCall.h#L67-L68), the revision existing libSceJsc code cites for 3.20 exports. That revision declares the class in namespace `Deprecated`, which is what the console exports; the PS5 WebKit 11.x tree has the same operator bodies but moved the class to namespace `Inspector`, whose mangled names hash to different NIDs. Those operators exist to stop `MarkedArgumentBuffer` from being heap allocated: in a release build they ignore the size, allocate nothing and return `0xbadbeef`. The licence notice of that header is added next to the existing ones. A debt fragment records the open question: if the console build enables `ASSERT_NOT_REACHED`, it would crash here instead.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Runtime results below were recorded during development. The filing review did not rerun the full build.

Linux x86-64, Release. The new `TestForbiddenAllocation` case in `jsc_script_call_argument_handler` covers `operator new` with sizes 0 and one object, and `operator new[]` with sizes four objects and `SIZE_MAX`. `ctest --test-dir build -R '^jsc_'`: 30/30 passed. `tools/check_conventions.py` and `tools/debt_fold.py --check` pass. Not compared with a console module. `tools/pr_overlap.py --branch` against all 2,395 open upstream PRs, with upstream `main` at 4a7fd1c405: no overlap. #23801 could not be compared automatically because it conflicts with `main`; a manual check found that it removes neither export.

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
