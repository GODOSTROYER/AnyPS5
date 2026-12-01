### What

Implements the 8 `libSceFreeTypeOl` exports for the FreeType 2.4.11 `smooth-lcd` and `smooth-lcdv` renderers: `sceFreeTypeOlFtaAddModuleSmoothLcd{,v}`, `sceFreeTypeOlFtaRemoveModuleSmoothLcd{,v}`, `sceFreeTypeOlFtaSupportRendererSmoothLcd{,v}` and `sceFreeTypeOlFtaExportModuleSmoothLcd{,v}` (`NLA7bmDS1jc`, `xcJCXHqBrjE`, `xtb9fOR6ilA`, `6z2P2V2XCiI`, `M94SjXo-UVA`, `Ns9a-LjOcDw`, `+bRRhPeBqZI`, `q7kTOFaQrW4`).

The existing debt objected that aliasing the bundled `smooth` renderer would get add and remove wrong, so these are two distinct host `FT_Renderer_Class` objects instead. They copy the bundled `ft_smooth_renderer_class` and keep the 2.4.11 [ftsmooth.c](https://github.com/freetype/freetype/blob/c6a66b49e64e9a21c013f23c867d238cf1aa98cb/src/smooth/ftsmooth.c) names, versions (0x10000 / 0x20000), glyph format and error order: a wrong format returns `Invalid_Argument`, then any mode other than the renderer's single mode returns `Cannot_Render_Glyph`. Rendering is delegated to the bundled smooth renderer. Add, remove, support and export follow the existing 18-module wrappers, including the guest class record and `sceFreeTypeOl(Fta)AddModule` round trip. The system-deps build keeps all 8 NIDs as throwing stubs.

Debt fragment `docs/dev/debt/changes/feat-freetype-family-exports.md` records how output and module sets differ from 2.4.11: bundled Harmony LCD geometry, the LCD geometry reset when a module is added, bundled `smooth` also rendering LCD modes, and `SupportModules` not registering the two renderers. The counts in the `libSceFreeTypeOl.md` prose are updated in place.

Still throwing (class C, already recorded in debt): Raster5 add/export/remove/support (the module is absent from the bundled FreeType, and 2.4.11's behaviour depends on the build option `FT_RASTER_OPTION_ANTI_ALIASING`), `FT_Done_Memory` and `FT_Get_Module_Interface` in Ol, and `FT_Set_Debug_Hook` in Ot. The other pending FreeType-family exports are claimed by open upstream PRs #15052, #10897, #21990 and #18083. #18083 and #21990 also rewrite the count prose in `docs/dev/debt/libSceFreeTypeOl.md`; that file merges with `union` (`.gitattributes`), so whichever lands second must fix those counts by hand. No shared exports with #18083 or #21990; neighbouring `Export.cpp` deletions and overlapping export-count prose in `libSceFreeTypeOl.md` need reconciliation whichever lands second.

`tools/progress.py --compare` (main → this branch): 6 implemented, 2 declared (the export calls, which return static records whose method slots throw, like the existing export calls), 8 stubs removed.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Results below were recorded during development; the full build was not rerun after the final rebase.

Linux (x86-64, Release, Ninja). `ctest --test-dir build -R 'guest_freetype_ol|guest_freetype_outline_border'`: 11/11 pass. `guest_freetype_ol_modules` adds coverage for add/remove/support/export of both renderers, null and invalid libraries, the guest record round trip, `FT_Render_Glyph` through each renderer with `smooth` removed (LCD and LCD_V succeed with inked bitmaps of the right pixel mode, other modes fail, and the slot is left unchanged), and removal. `ctest --test-dir build -R freetype`: 114/114 pass. `python3 tools/check_conventions.py` and `python3 tools/debt_fold.py --check` pass. `tools/pr_overlap.py --branch upstream/freetype-family-exports`: no shared exports with any open pull request; #18083 and #21990 delete neighbouring stubs in `libSceFreeTypeOl/Export.cpp` and edit overlapping export-count prose in `libSceFreeTypeOl.md`, so whichever lands second needs those bookkeeping edits reconciled.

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
