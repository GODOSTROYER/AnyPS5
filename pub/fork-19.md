### What

This closes behaviour gaps in partially implemented libSceNKWebKit exports. Each gap is fully determined by PS5 WebKit 11.x at [80f77e94](https://github.com/neonmodder123/PS5-WebKit-11.x/tree/80f77e94c63ee7202eec3d4b5b1a021dd89011ba).

- **`SecurityOriginData::securityOrigin() const`:** a local scheme other than exactly `file` (for example a registered local scheme, or `FILE`) used to throw. It now takes the file path from `URL{toString()}.fileSystemPath()`, as `SecurityOrigin::initializeShared` does. The new helper is `src/SecurityOriginDataUrl.cpp`. In `SecurityOrigin.cpp` only `CreateFromData` and its call site change.
- **`SecurityOrigin::canDisplay(const URL&)`:** a `file` origin with a `file:` URL now returns false when `FileSystem::filesHaveSameVolume(m_filePath, url.fileSystemPath())` is false. This follows the pinned [SecurityOrigin.cpp](https://github.com/neonmodder123/PS5-WebKit-11.x/blob/80f77e94c63ee7202eec3d4b5b1a021dd89011ba/Source/WebCore/page/SecurityOrigin.cpp#L359). The project already implements `filesHaveSameVolume`.
- **`operator<<(TextStream&, const Color&)`:** inline colors flagged `UseColorFunctionSerialization` are written as `color(srgb …)`, following the pinned ColorSerialization.cpp. Out-of-line colors still throw, because the project has no out-of-line `Color` model.
- **`serializationForCSS(const Color&)` and `serializationForRenderTreeAsText(const Color&)`:** these handle the same flag instead of throwing. An inline color flagged `UseColorFunctionSerialization` has each byte divided by `255.0f` and is written as `color(srgb …)`, as the pinned [ColorSerialization.cpp](https://github.com/neonmodder123/PS5-WebKit-11.x/blob/80f77e94c63ee7202eec3d4b5b1a021dd89011ba/Source/WebCore/platform/graphics/ColorSerialization.cpp) does through `serializationUsingColorFunction`. Out-of-line colors still throw. `WebCoreColorSpaces.cpp` adds `Derived from` lines for the pinned `ColorSerialization.cpp` and `ColorConversion.h` and their two Apple notices.

**Debt.** The entries describing these paths exist only in fragments that are already on `main` but not yet folded. `debt_fold.py` matches `change` and `remove` against the folded file, and it allows only one fragment per entry. So those fragments are edited in place instead of adding a new one: `feat-nkwebkit-color-text-stream.md`, `feat-libscenkwebkit-security-origin.md`, `feat-libscenkwebkit-origin-access-checks.md` and `feat-nkwebkit-color-css-serialization.md`. If those fragments are folded on `main` before this merges, this PR needs a rebase that moves its edits to the folded entries.

**Not done.** Of the other partially implemented exports reviewed together with the first three, 37 still reach `NotImplemented`. Each was checked for whether its remaining path could be made faithful:
- **Invalid-pointer guards, left as they are (10):** the `BasicColorMatrixFilterOperation` and `BasicComponentTransferFilterOperation` paths. Their only throws are guest-memory guards.
- **Need an engine (16):**
  - the `blob:` origin cache (`canRequest`, `create`, `createFromString`);
  - the media engine's MIME types (`canShowMIMEType`, `isSupportedMediaMIMEType` and the two WK wrappers);
  - user-gesture tokens;
  - `DragImage` destruction;
  - DOM node destruction in `TreeWalker`.
- **Skipped because an open PR claims their class (11):** `SettingsBase::set*FontFamily` (#27747) and `TranslateTransformOperation` (#27761).

Claim check: for each function, the open PRs that claim its class or touch its file were diffed against their merge base. None changes these bodies.

`tools/progress.py --compare` (`main` 4a7fd1c405 → this branch): +1 implemented (`SecurityOriginData::securityOrigin`); libSceNKWebKit goes from 4421/11253 to 4422/11253. `canDisplay`, `operator<<` and the two `Color` serializations still keep other documented throwing paths, so progress.py counts them as todo.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Results below were recorded during development; the full build was not rerun after the final rebase.

Linux x86-64, Release.
- `tests/ColorTextStream.cpp` checks `color(srgb …)` output with and without alpha, plus the out-of-line throw. It also has 7 new cases that call both `Color` overloads, `serializationForCSS` and `serializationForRenderTreeAsText`, on flagged inline colors, with and without the semantic flag and with alpha from 0 to 0xFF, and check the same `color(srgb …)` text from each.
- `tests/WebCoreColorSpaces.cpp` now checks that an out-of-line color throws in both `Color` overloads, with and without the color-function flag.
- `tests/SecurityOrigin.cpp` checks `FILE://x` → `/` and registered local schemes with and without a port.
- `tests/SecurityOriginAccess.cpp` checks `canDisplay` for a file origin on the same volume, a missing file, a null path, missing local-resource permission, and the case-sensitive `FILE` origin.
- Before the `Color` overload change: `ctest --test-dir build -R 'nkwebkit|webcore|wtf'`: 343/343 pass; `public_headers`: 65/65 pass.
- After it: `nkwebkit_colortextstream`, `nkwebkit_webcorecolorserialization` and `nkwebkit_webcorecolorspaces`: 3/3 pass.
- `tools/check_conventions.py` and `tools/debt_fold.py --check` pass.
- `tools/pr_overlap.py` could not reach the GitHub API here; it will be run before marking this ready.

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
