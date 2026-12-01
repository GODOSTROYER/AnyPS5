### What
Implements nine libSceJsc WTF exports, across five new implementation files under `core/libs/prx/libSceJsc/src/`:
- `WTF::JSONImpl::Value::escapeString(StringBuilder&, StringView)` (`WtfJsonEscape.cpp`). It appends through libSceNKWebKit's existing `StringBuilder::appendCharacters`, reached by a new last field of the libSceJsc API bridge, so no second `StringBuilder` model is added.
- `WTF::AtomStringImpl::add(const LChar*)`, `add(const UChar*)` and `WTF::Persistence::Coder<AtomString>::decode` (`WtfAtomString.cpp`). They keep a per-thread atom table, use the WTF `StringHasher` and the atom and 8-bit flag bits, and follow `create8BitIfPossible` and `addSlowCase`.
- `WTF::openLatin1UTextProvider` (`WtfTextBreak.cpp`): the Latin-1 `UText` provider with `APS5_VABI` callbacks and a private copy of ICU 68.2 `utext_setup`, because libSceIcu's export throws.
- `WTF::StackTrace::captureStackTrace`, `demangle` and `dump` (`WtfStackTrace.cpp`), under the PlayStation configuration without `HAVE(BACKTRACE)` or `HAVE(DLADDR)`.
- `WTF::FileSystemImpl::openTemporaryFile` (`WtfTemporaryFile.cpp`): `TMPDIR` or `/tmp` through libScePosixForWebKit `mkstemp`. libSceJsc now links libScePosixForWebKit.

The PS5 WebKit 11.x tree (80f77e94) lacks most of these signatures, so the code follows WebKit c55364d53f97, which existing libSceJsc code already cites; 11.x is used only for PlayStation configuration.

Still throwing, with reasons in the debt fragments:
- `AtomString::init` and `PrivateSymbolImpl::createNullSymbol`: they need the static atom and `s_emptyAtomString` data objects, which the project does not provide.
- The empty-string path of the three atom exports: it needs the same static data. For this reason `tools/progress.py` still counts the three atom exports as todo.
- `acquireLineBreakIterator`, `releaseLineBreakIterator`, `LineBreakIteratorPool::sharedPool` and both `TextBreakIterator` constructors: they are absent from 11.x, the pool layout cannot be pinned, and every libSceIcu `ubrk_*` throws.
- `Lock::unlockFairlySlow`: it is unknown whether the console's libSceJsc shares libSceNKWebKit's `ParkingLot`.

`tools/progress.py --module libSceJsc`: 129 done / 608 todo on `main`, 135 / 602 here.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Runtime results below were recorded during development. The filing review did not rerun the full build.

Linux x86-64, Release.
- `ctest --test-dir build -R '^jsc_'`: 35/35 passed. This includes the new `jsc_wtf_json_escape`, `jsc_wtf_atom_string`, `jsc_wtf_text_break`, `jsc_wtf_stack_trace` and `jsc_wtf_temporary_file`, each under 0.05 s.
- `nkwebkit_jscapibridge`, `nkwebkit_jscpersistencebridge`, `nkwebkit_jsctextbridge` and `nkwebkit_jscurlbridge`: 4/4 passed. `nkwebkit_jscapibridge` gains an end-to-end `escapeString` case through libSceNKWebKit's real `StringBuilder`.
- `tools/check_conventions.py` and `tools/debt_fold.py --check` pass.
- Not compared with a console module.
- `tools/pr_overlap.py --branch` against all 2,395 open upstream PRs, with upstream `main` at 4a7fd1c405: #18430, #18442 and #25726 edit neighbouring regions of `Export.cpp` and `InventoryExports.hpp`, but none removes any export this PR implements; whichever merges second needs a trivial rebase. #23801 conflicts with `main`, so it could not be compared automatically; a manual check found that it removes none of these exports.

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
