### What

Renames 78 of the 475 `libSceNKWebKit` NID placeholders: 56 `libSceNKWebKitUnknown_*` and 22 `libSceNKWebKitLegacyUnknown_*`. Each new name is a mangled symbol for which `tools/nid_names.py` `compute_nid(name) == NID`. This is naming only: every renamed export still throws through `NotImplemented_nid_no_patch(__func__)`, and none of the new names exists elsewhere in `core/libs`. The 56 `Unknown` rows of the "Additional callable exports" table are changed to the names through `docs/dev/debt/changes/nkwebkit-name-unknown-exports.md`. The Legacy placeholders have no debt rows.

Method: the WebKit headers (WTF, bmalloc, JavaScriptCore, WebCore with PAL, and the WebKit C API) were parsed with libclang 18. The parse used libc++ 18 configured with inline namespace `std::__sce_v2` carrying the `__sce_v2` ABI tag, the PlayStation port defines (`WTF_PLATFORM_PLAYSTATION`, `__FreeBSD__`) and a `cmakeconfig.h` built from each revision's `WebKitFeatures.cmake` and `OptionsPlayStation.cmake`. Every function, ctor/dtor variant, implicit special member, thunk (`_ZThn`/`_ZTv0_n`), vtable, typeinfo and static member was emitted from that parse and hashed. The overlay reproduces the libwebrtc result `_ZNK3rtc9IPAddress8ToStringB8__sce_v2Ev` -> `qFYB-adjVIM`. None of the matches carries `B8__sce_v2`.

Per-revision matches (113 distinct names; no NID matched two different names):

| Revision | Date | Matches | Only at this revision |
| --- | --- | ---: | ---: |
| WebKit `c55364d53f971f63a709976f168d932d558b8909` | 2020-09-10 | 97 | 0 |
| WebKit `73a35b43be7ae44c084885bd3fa4b403e59723c8` | 2020-08-04 | 97 | 0 |
| WebKit `41412390dcd775cf7b24a32d6b864c9e386e4859` | 2020-11 | 93 | 0 |
| PS5-WebKit-11.x `80f77e94c63ee7202eec3d4b5b1a021dd89011ba` | 11.x pin | 80 | 16 |

- 64 names match at all four revisions.
- 29 match at the three 2020 revisions only.
- 4 match at c55364d5 and 73a35b43 but not at 41412390. These are the `StaticNodeList` ctors (C1, C2), `StaticNodeList::create`, and `InspectorInstrumentationWebKit::interceptResponse`, whose parameters mangle `WTF::DumbPtrTraits`, which 41412390 had already replaced with `RawPtrTraits`.
- The 16 pin-only names are Sony or later additions. Examples are `DeprecatedGlobalSettings::setPlayStationMediaPlayerEnabled`, the `FocusController` editable-element helpers, `AuthenticationChallenge` request URL/main-frame accessors, `CurlSSLHandle::setAdditionalRootCA` and `MediaPlayer::contentTypeRaw`. So the inventory mixes a 2020-era export set with 11.x-era names.

A quick pass over the ctor/dtor variants, thunks and class vtables/typeinfo of the 8905 already known names found 4 names, all included above.

Dropped: 35 more hash-verified names, all `libSceNKWebKitLegacyUnknown_*`, whose placeholders sit within the hunks (or within 2 lines of them) of open upstream PRs (#18395, #22450, #22480, #22481, #22482, #22556, #22557, #22937, #23755, #24019, #24154, #24965, #24980, #25565, #25785, #26401, #27957, #28452). Including them added conflict hunks to those 18 PRs. They can be renamed after those PRs land.

Not reached: names declared only in generated headers. WebKit's generator scripts (bytecode, inspector protocol, builtins, IDL bindings, `Settings.h`) were not run, so those headers were stubbed. The other 362 placeholders (397 left, minus the 35 dropped names above) are likely dominated by generated `JS*` bindings and inspector dispatchers.

Overlap: `tools/pr_overlap.py` could not reach the GitHub API here; it will be run before marking this ready. Instead, the heads of the 236 open upstream PRs that touch `libSceNKWebKit` were fetched (`refs/pull/N/head`). For the 162 that touch `Export.cpp`, `InventoryExports.hpp` or `LegacyExports.hpp`, conflict markers from `git merge-tree` of each PR with this branch were compared against each PR with `main`: none gains a conflict hunk. In all 236, the diff against the merge base adds or removes none of the 78 names, placeholders or NIDs, and no pending debt fragment changes these rows.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Results below were recorded during development; the full build was not rerun after the final rebase.

Linux x86-64 (Ubuntu 24.04, GCC), Release. `libSceNKWebKit` and its 338 test targets were built; `ctest -R nkwebkit` passed 325/325. `python3 tools/check_conventions.py`: all checks passed. `python3 tools/debt_fold.py --check`: passes. `tools/progress.py --module libSceNKWebKit` gives 4421/11253 on both `main` and this branch, as expected for renames that keep throwing.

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
