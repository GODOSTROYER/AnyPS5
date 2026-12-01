### What
Gives 16 libSceNpManager placeholder exports their real names. This is naming only: all 16 still throw through `NotImplemented_nid_no_patch`. Each name was found by recomputing candidate spellings with `tools/nid_names.py` `compute_nid` until it reproduced the placeholder's NID exactly. Nothing is assigned by ordinal or neighbouring address.

| NID | Name |
| --- | --- |
| `qp-DvqvPOYM` | `sceNpTpipAbortRequest` |
| `mtowPSR0JN8` | `sceNpTpipCreateRequest` |
| `jBLJpaqaV1A` | `sceNpTpipDeleteRequest` |
| `SSuF3qPYjgA` | `sceNpTpipCheckPlus` |
| `ZKqJVpTOtW0` | `sceNpTpipCheckPremium` |
| `zLktx8v2g+Y` | `sceNpTpipSetCommerceDialogPremiumResult` |
| `LpAjW2-Kc14` | `sceNpTpipSetPrimaryDeviceAccountIdList` |
| `+JmXFo3Jh6g` | `sceNpManagerSdkUtilConvertOldAuthServerError` |
| `+pfQKES7Ghc` | `sceNpPush2UnsetDataType` |
| `6ijl2h7IowA` | `sceNpPush2SetPushContextId` |
| `3ikctjJYPtk` | `sceNpPush2UnsetPushContextId` |
| `+RtbJcybMNk` | `_ZN3sce2np3ipc14service_client13WaitEventFlagEijmjPmj` |
| `VGkLQcESh5k` | `_ZN3sce2np12NpHttpClient23CloseAllIdleConnectionsEv` |
| `HZg8fgworHI` | `_ZN3sce2np8NpTicketC2EP16SceNpAllocatorEx` |
| `glO5Roao0-0` | `_ZN3sce2np8NpTicketC1EP16SceNpAllocatorEx` |
| `K2pL81xeJA0` | `_ZN3sce2np11NpHttpTransC1EP16SceNpAllocatorEx` |

- **Still throwing:** no existing model or document determines the behaviour of any of the 16:
  - the Tpip requests and checks;
  - the Push2 context ids and data types (`sceNpPush2SetDataType` itself still throws);
  - what the `NpTicket` allocator constructors write (only its layout, destructors and `Clear` are modelled);
  - `NpHttpTrans`/`NpHttpClient`, whose `sce::np::HttpTrans` bases in libSceNpCommon are placeholders.
- **Placement and declarations:**
  - The five older Tpip placeholders move into `Export.cpp`'s named block.
  - The other 11 sit in sorted position in `AdditionalExports.cpp`, with their headers updated.
- **Debt:**
  - The "Older callable NIDs" entry now lists only `70N4VzVCpQg` and `tmnDjDmI3AI` as unknown.
  - The 11 table rows get their names.
  - The identity-evidence paragraph, prose outside any entry and so edited directly in `libSceNpManager.md` rather than through the fragment, now reads 44 named / 104 NID-only.
  - A new entry records that these names are matched by NID hash only, not by an ABI source, and that their return types and behaviour are unknown.
- **Context for reviewers:** every pending libSceNpManager family was checked for a larger, faithful implementation. NpHttpClient/NpHttpTrans, the `sceNpAsmClient*`/`sceNpAsm*` calls, `sceNpManagerInt*`, Push Start/Stop and `ipc::service_client` all need console-measured argument checks or firmware layouts that are not public. The 14 NP memory allocators belong to #28361. So this PR is limited to verified names.

`tools/pr_overlap.py` could not reach the GitHub API here; it will be run before marking this ready.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Results below were recorded during development; the full build was not rerun after the final rebase.

Linux x86-64, Release.
- `libSceNpManager` builds, and every new name is a defined dynamic symbol in the built module.
- The exported NID set is unchanged: 553 before and after, nothing lost or duplicated.
- All 16 names reproduce their NIDs with `tools/nid_names.py` `compute_nid`.
- `ctest -R '[Nn][Pp]_?[Mm]anager'`: 2/2 passed.
- These checks pass: `tools/check_conventions.py`, `tools/debt_fold.py --check` and `core/libs/tests/test_public_headers.py --audit-only` (413 libraries, 35117 exports).
- `tools/progress.py --module libSceNpManager`: 229 done / 322 todo on `main` and here. Nothing new runs, so nothing moves to done.
- Not compared with a console module.
- Overlap was checked by scanning the stubs removed in every open pull request's `refs/pull/*/merge` diff; none touches these placeholders.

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
