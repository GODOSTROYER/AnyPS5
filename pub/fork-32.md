### What

Stacked on #28556 (`chore(nkwebkit): name 78 unknown exports from their NIDs`): this branch carries that PR's commit unchanged, and this PR's own change is the last commit. Review and merge #28556 first. This PR implements 16 of the exports #28556 named, all pure or layout-free:

- `WebCore::AuthenticationChallenge::protectionSpaceServerTypeFromURI(const URL&, bool)` and `authenticationSchemeFromCurlAuth(long)`, from WebKit c55364d53f97 `AuthenticationChallengeCurl.cpp` and `URL::protocolIs`. Both names also match the 11.x pin. They are private non-static members whose `this` is never read; they return the 2020 `ProtectionSpaceServerType`/`ProtectionSpaceAuthenticationScheme` values, which equal the existing `LegacyProtectionSpaceBase` constants, and decode `CURLAUTH_*` bits 0-3.
- `WTF::MediaTimeRange` C1/C2: both bounds are set to `MediaTime()` (0, 10000000, `Valid`) in the existing pinned 32-byte `MediaTimeRange` layout. Its `WTF_MAKE_STRUCT_FAST_ALLOCATED` operators (`new`, `new[]`, `delete`, `delete[]`, both placement forms and the `NotNullTag` placement form) forward to `WTF::fastMalloc`/`fastFree` or return the supplied storage, following the `GLContext`/`LibWebRTCProvider` precedent in `WtfMemory.cpp`.
- The `NotNullTag` placement `operator new` of `Inspector::InspectorTargetAgent`, `WebCore::NowPlayingManager`, `WebCore::PrewarmInformation` (plus its placement `new[]`) and `WebCore::MediaRecorderProvider`: these return the supplied storage.

Skipped:
- `determineProxyPort`: it needs the `defaultPortForProtocol` testing-override map private to `UrlHelpers.cpp`, and c55364d53f97's `URLParser::defaultPortForProtocol` returns an engaged 0 for `w` schemes longer than three characters, where the repo's `DefaultPort` returns none. The gap is recorded in debt.
- `removeLeadingAndTrailingQuotes` and `ResourceResponse::isAppendableHeader`: #28556 held these renames back because of open-PR conflicts.
- The placement `new` of `AsyncFileStream` (#27766), `InspectorAuditAgent` (#23860, #28452), `InspectorFrontendClientLocal::Settings` (#23468, #23860), `MIMETypeCache` (#26441) and `StaticNodeList` (#28452), because open PRs model those classes. #27907 (AuthenticationChallengeBase) and #27910 (MediaTimeRange JSON) only add guest-pointer checks to code already on `main` and touch none of these functions.

Files: new source, header and test files; stub and declaration deletions in `Export.cpp`, `InventoryExports.hpp` and `LegacyExports.hpp`; and two includes in `libSceNKWebKit.hpp`, for `CurlAuthenticationChallengeExports.hpp` and `FastAllocatedExports.hpp`, so the public header audit reaches the new declarations.

Debt: this PR's own fragment, `docs/dev/debt/changes/feat-nkwebkit-named-curl-helpers.md`, adds two Functional entries: the curl helpers (with `determineProxyPort` still throwing) and the `MediaTimeRange` constructors and fast-allocated operators. 14 of the 16 exports have rows that #28556's fragment `nkwebkit-name-unknown-exports.md` changes to their names. Those 14 rows become `## remove` lines in that same fragment, because `debt_fold.py` refuses two fragments that change one row.

Overlap: `tools/pr_overlap.py` could not reach the GitHub API here; it will be run before marking this ready. Against the fetched heads of all 236 open upstream PRs touching `libSceNKWebKit`, `git merge-tree` of the 162 that touch `Export.cpp`, `InventoryExports.hpp` or `LegacyExports.hpp` adds no conflict hunk compared with `main`. None of the 236 touches the new files, and the class check above covers the rest. The two umbrella includes came after that check. #23847 adds `WtfRunLoopExports.hpp` after `WtfMediaTimeRangeExports.hpp` in `libSceNKWebKit.hpp`, the line where this PR adds `FastAllocatedExports.hpp`, so whichever lands second rebases that line.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Results below were recorded during development; the full build was not rerun after the final rebase.

Linux x86-64 (Ubuntu 24.04, GCC), Release. New tests: `nkwebkit_curlauthenticationchallengehelpers` covers server types for https/http/ftp/ftps/socks5, case folding, invalid, empty and 16-bit URLs, a null URL throwing, and each `CURLAUTH` bit with its precedence. `nkwebkit_fastallocatedoperators` covers both constructors over garbage, a null `this` throwing, heap operator round trips, null deletes and all placement forms. `ctest -R nkwebkit` passed 327/327. `tools/progress.py --module libSceNKWebKit` went from 4421/11253 on `main` and #28556 to 4437/11253 here.

After the umbrella includes and the fragment split: `python3 tools/check_conventions.py`: all checks passed. `python3 tools/debt_fold.py --check` and `python3 core/libs/tests/test_public_headers.py --audit-only` pass.

### Checklist
<!-- Rules behind each item: https://github.com/boykopovar/AnyPS5/blob/main/CONTRIBUTING.md -->
- [x] Based on current `main`; no other open PR implements the same functions
- [x] One topic per PR; follow-ups go in a new PR
- [x] No comments in code except [technical debt](https://github.com/boykopovar/AnyPS5/blob/main/docs/dev/CONVENTIONS.md) and the licence notice of code adapted from upstream (see AGENTS.md)
- [x] Unimplemented paths throw (`NotImplemented_nid_no_patch`); silent stubs are listed under Silent stubs in their library's [technical debt](https://github.com/boykopovar/AnyPS5/tree/main/docs/dev/debt) file
- [x] No notes, investigation `.md` files or images added to the repository (attach them to this PR)
- [x] New third-party code is a submodule built from source
- [x] Generic behaviour, not specific to one title
- [x] Depends on: #28556
- [x] Fixes: none
- [x] Unblocks: none
- [x] GPUs tested: n/a
- [x] AI-assisted: yes

<sub>Written with Claude Opus 5.5 (Claude Code).</sub>

Signed-off-by: Arnav Bule <94260402+GODOSTROYER@users.noreply.github.com>
