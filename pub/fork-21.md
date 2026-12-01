### What

Implements 24 WebCore value-object exports in libSceNKWebKit and gives real prototypes to 11 more that still throw on paths the module cannot model. `tools/progress.py --module libSceNKWebKit` goes from 4421 to 4445 of 11253 (+24).

- Fully implemented (24):
  - `Gradient` ×7: `create`, `addColorStop`, `setSortedColorStops`, `setSpreadMethod`, `setGradientSpaceTransform`, D1, D2
  - `Pattern` ×4: `create`, `setPatternSpaceTransform`, D1, D2
  - `PutImageData` `Ref<ImageData>&&` constructors ×2
  - `HitTestLocation` default and copy constructors ×4
  - `GraphicsLayerTransform` ×2
  - `KeyframeValueList::insert`
  - `PasteboardImage` constructors ×2
  - `MIMETypeRegistry::systemPreviewMIMETypes` and `supportedNonImageMIMETypes`, built on a new `WTF::HashSet<String, ASCIICaseInsensitiveHash>` model matching the pinned HashTable `add()` (cross-checked against an independent Python model)
- Real prototypes, but still throwing on paths the module cannot model (11):
  - The `PutImageData` `const ImageData&` constructors, and the D0/D1/D2 destructors when they drop the last ImageData. These need JSC `Uint8ClampedArray`.
  - The `Animation` constructors (`noneAtom` and the CubicBezierTimingFunction vtable); the destructors throw only on the last atom or external string.
  - The `PasteboardImage` destructors, on the last `SharedBuffer` only.
- Left as stubs, with debt entries (3):
  - `SecurityOrigin::create(String, String, Optional<uint16_t>)` and `canAccessStorage`: they need the c55364 SecurityOrigin layout, and the module models the 11.x one.
  - `MIMETypeRegistry::supportedMediaMIMETypes`: it calls `MediaPlayer::getSupportedTypes` at the pin.

Revisions: the 24 `LegacyExports.hpp` (3.20) symbols do not match the 11.x pin. They use `WTF::Variant`, `WTF::Optional`, `DumbPtrTraits` and `Gradient::ColorStop`, so they follow WebKit c55364d53f97, whose declarations produce exactly these mangled names. The module already cites c55364d53f97 for 3.20 exports. The 14 `InventoryExports.hpp` symbols follow the pinned PS5 WebKit 11.x tree at 80f77e94.

`Pattern`: both revisions export `WebCore::Pattern::~Pattern` under one name, but the 3.20 `create` builds a 72-byte c55364 object while the 11.x object is 104 bytes. `create` records each object it builds in a mutex-protected registry, and the shared `~Pattern` (D1 and D2) destroys a recorded object with the 72-byte 3.20 layout, releasing its `Image`, and any other with the 104-byte 11.x layout. The c55364 constructor is private ([Pattern.h L81-82](https://github.com/WebKit/WebKit/blob/c55364d53f971f63a709976f168d932d558b8909/Source/WebCore/platform/graphics/Pattern.h#L81-L82)), defined out of line in `Pattern.cpp` and not exported, so `create` is the only way to make a 3.20 Pattern. A 3.20 object freed without `~Pattern` stays in the registry; the debt entry states that limit.

`PasteboardImage`: `SharedBuffer` is `ThreadSafeRefCounted`, so `~PasteboardImage` reads and decrements its count atomically (`std::atomic_ref` with a compare-exchange loop) and throws instead of taking it to zero, because `SharedBuffer::~SharedBuffer` is not implemented.

Licences: every adapted file names each upstream file it follows in its own pinned `Derived from` line, followed by that file's notice copied verbatim from WebKit c55364d53f97 or the PS5 WebKit 11.x pin.

Headers: the 9 new export headers are included from `libSceNKWebKit.hpp`, so the public header audit reaches their declarations.

Every layout is source-derived and pinned with `static_assert`; none is console-measured. Debt entries are in `docs/dev/debt/changes/nkwebkit-k2-webcore-values.md`. It records that `supportedNonImageMIMETypes` is built with the pin's quadratic probing while 3.20 titles' inlined lookups step by `doubleHash`, so one table cannot serve both probe orders. It also removes 11 NID rows: those of the 9 implemented inventory symbols and of the `Animation` D1 and D2 that this PR now gives bodies.

Overlap: `tools/pr_overlap.py` could not reach the GitHub API here; it will be run before marking this ready. Instead, the 2276 open upstream PRs were listed (search API) and every `refs/pull/N/head` was fetched. For each PR whose `core/libs/prx/libSceNKWebKit` tree differs from its merge base with `main` (273 PRs at the time of this scan), its diff was searched for the 38 symbols and class names of this PR.
- None claims or modifies one of these functions.
- #23755 adds a `FillRectWithGradient` that only increments a Gradient refcount, at offset 0, consistent with this layout.
- #1036 and #862 have no merge base; neither tree contains an implementation of these functions.
- Textual conflicts, with none of these exports involved: #18395, #22450, #22556 and #22557 edit neighbouring stubs in `Export.cpp` and `LegacyExports.hpp`, and #27746, #28183 and #28184 add includes at the end of `libSceNKWebKit.hpp`, where this PR adds its nine. Whichever lands second rebases.

### Tested
<!-- OS, title or homebrew, what was checked. "Not tested" is a valid answer. A performance change: the summary lines of main and of this PR from the same machine and scene, with the traces attached, captured as the Performance report issue form describes. -->
Results below were recorded during development; the full build was not rerun after the final rebase.

Linux x86-64, GCC, Release, `-DBUILD_TESTING=ON`; no title.
- Ten new test programs (`nkwebkit_webcoregradient`, `webcorepattern`, `displaylistputimagedata`, `hittestlocationlifetime`, `graphicslayertransform`, `webcoreanimationdata`, `keyframevaluelist`, `pasteboardimage`, `wtfstringhashset`, `mimetypelists`) pass, also at the final commit.
- `nkwebkit_webcorepattern` covers the 3.20 path end to end: objects from `create` destroyed through the exported D1 and D2 and freed with `fastFree`, as a title's inlined deref does; the last `Image` reference deleted; a null tile; an `Image` without a destructor throwing before its count changes; and 4 threads each running 500 `create`/D1 cycles.
- `ctest -R 'nkwebkit|webcore|wtf'`: 353/353 passed.
- `public_headers`: 65/65 passed after the umbrella includes.
- `libs_libSceNKWebKit` builds.
- `tools/check_conventions.py`: all checks passed.
- `tools/debt_fold.py --check`: passes.
- The MIME hash tables were cross-checked against an independent Python model of the WebKit algorithm.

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
