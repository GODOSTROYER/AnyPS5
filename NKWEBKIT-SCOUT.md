# libSceNKWebKit scout: unclaimed stubs and chunk plan

Checkout: `/home/user/AnyPS5` at `184c5100c1` (origin/main = HEAD). Not edited.
`tools/progress.py --module libSceNKWebKit`: **4421 done, 6832 todo**. Of the todo stubs, 6761 are plain stubs in `Export.cpp`. The other 71 are partial implementations in `src/*.cpp` that still reach `NotImplemented_nid_no_patch` (for example calculated `Length`, or guest-pointer failure paths).

Data files are in `scratchpad/scout/nkwebkit/`:
- `chunks.txt`: one line per todo stub, all 6832.
- `stubs_full.json`: stub, group, class, claims and mentions.
- `claims_v2.jsonl`: one record per PR.
- `nk_prs.txt`, `nk_mb.txt`: the PRs that touch the module, with merge bases.
- `nk_numstat.txt`: per-file edit counts.
- `klass_table.txt`: unclaimed and claimed counts per class.
- Scripts: `inv.py`, `classify.py`, `claim_one.sh`, `claimcmp_v2.py`, `mentions.py`, `analyze.py`, `chunks.py`.

## 0. Pinned WebKit copy: it is not complete

`scratchpad/scout/wk` is at the pinned commit `80f77e94c63ee7202eec3d4b5b1a021dd89011ba`. The remote is `neonmodder123/PS5-WebKit-11.x` and the working tree is clean.

It is a **`blob:none` partial clone with a sparse checkout**. Only `Source/JavaScriptCore`, `Source/WTF` and `Source/bmalloc` are present (0 missing blobs).

`Source/WebCore` has only **99 of 13276 blobs** locally. Every file under `platform/graphics/{transforms,filters,displaylists,iso}`, `platform/network`, `page` and so on is missing. Git trees (path listings) are all present, so file names at the pin can be cited exactly, but WebCore file contents cannot be read without a lazy fetch, which is a download.

Effect on the plan:
- **K1** (WTF/JSC) can be done fully from the local copy.
- **K2, F1, F2 and S1** need WebCore files from the pin. Fetch only those files: `git -C wk sparse-checkout add <paths>`, or `git -C wk show 80f77e94:<path>`, which lazy-fetches the blob.

## 1. Method

1. **Inventory.** I parsed `todo_names` from `progress.py --json` on main, located each name's `APS5_VABI` definition (file:line), and demangled it with `c++filt`. Names were then classified by regex rules into 23 groups (`classify.py`).
2. **PRs that touch the module.** For each of the 2384 open PRs, I compared the `core/libs/prx/libSceNKWebKit` tree hash at the PR head with the hash at its merge base with origin/main. Merge bases were computed in one pass from `git rev-list --parents --stdin --not origin/main`; this matches `git merge-base` on every spot check and on 143 cross-checked PRs.
   - Result: **236 open PRs touch NKWebKit**. This is identical to the per-PR file lists already in `scout/prfiles`.
   - Per-PR `git diff` with three dots was not usable: about 20 s per PR at load average 45.
3. **Claims.** I adapted `icu/claimcmp2.py` as `claim_one.sh` plus `claimcmp_v2.py`. For each PR it runs `git archive` on the module at the head and at the merge base (base trees cached by tree hash), runs `progress.py --root` on both, and compares the results. A todo stub counts as claimed by a PR if one of these holds:
   - it is done at the head and not at the base (`impl`);
   - it is gone from the head (`removed`);
   - it is still todo at the head but its body is no longer the bare stub and differs from the base (`touched`, for partials).

   Added or moved bare stubs do not count. Without that rule, PR #13486, which merged a different main, falsely "touched" 4868 stubs.
4. **Mentions.** I scanned every PR head tree for added or removed tokens that are unclaimed stub names, compared with the PR's own base. Only 6 PRs mention unclaimed names without claiming them: #23073, #28184, #27724, #26441, #26431 and #27747. These are recorded as `touched-by=` in `chunks.txt`.
5. **Class-level conflicts.** If an open PR claims any member of a class, the class's remaining unclaimed members are **not** chunked. A second agent would otherwise build a competing layout model. These go to section X ("leave to claimant").

## 2. Inventory by group

The class columns use the task's scheme. **A**: layouts are pinned or derivable and value-type or utility code. **B**: needs a new layout model derived from source. **C**: needs a live engine, DOM, page graph or unknown console behaviour.

| Group | Class | Todo | Claimed by open PRs | Unclaimed stubs | Unclaimed partials |
|---|---|---:|---:|---:|---:|
| G01 TransformOperation family (Rotate/Scale/Skew/Matrix/Matrix3D/Identity/Perspective/Translate) | A | 113 | 108 | 2 | 3 |
| G02 FilterOperation family | A | 46 | 34 | 2 | 10 |
| G03a DisplayList value items (ctor/dtor) | A | 85 | 85 | 0 | 0 |
| G03b DisplayList items holding Path/Image/Gradient/State | B | 69 | 59 | 10 | 0 |
| G03c DisplayList Recorder/Replayer/DrawingContext | C | 17 | 1 | 16 | 0 |
| G04 ISO BMFF boxes + ISOWebVTTCue | A | 76 | 74 | 2 | 0 |
| G05 WTF PrintStream / printInternal / dump | A | 39 | 37 | 2 | 0 |
| G06 WTF strings, atoms, number formatting, URL helpers | A | 48 | 41 | 7 | 0 |
| G07 JSON writer + Inspector frontend events | B | 62 | 58 | 4 | 0 |
| G08 Geometry, colour and CSS-value leftovers | A | 49 | 23 | 25 | 1 |
| G09 HTTP/resource value records, SecurityOrigin, CORS/cache helpers | A | 63 | 38 | 21 | 4 |
| G10 SharedBuffer, Pasteboard data, HistoryItem, FileHandle, MIME cache, FormData, StorageMap, CachePayload | B | 143 | 112 | 29 | 2 |
| G11 Text encoding + ICU break iteration/collation | B | 32 | 7 | 25 | 0 |
| G12 WTF/bmalloc/PAL runtime (threads, RunLoop, MetaAllocator, memory pressure) | C | 124 | 64 | 60 | 0 |
| G13 JSC engine | C | 594 | 46 | 548 | 0 |
| G14 Inspector agents, backend dispatchers, InjectedScript, RemoteInspector | C | 462 | 209 | 253 | 0 |
| G15 WebCore JS bindings (JS*, toJS, throw*, backing map/set) | C | 668 | 12 | 656 | 0 |
| G16 DOM, editing, Page/Frame/FrameView, loader, render, events, Settings | C | 2253 | 169 | 2070 | 14 |
| G17 Graphics/compositing/fonts (CoordinatedGraphicsLayer, TextureMapper, GraphicsContext, Path, Font…) | C | 455 | 82 | 370 | 3 |
| G18 Media (MediaPlayer, HTMLMediaElement, SourceBuffer, sample maps…) | C | 249 | 16 | 233 | 0 |
| G19 Network/storage/session/loader infrastructure | C | 356 | 64 | 292 | 0 |
| G20 WebKit/JSC C API (WKBundlePage*, WKPage*, WKWebsiteDataStore*, WKContext*…) | C | 354 | 122 | 229 | 3 |
| G21 Unknown NIDs (`*Unknown*_nid_no_patch`) | C | 475 | 0 | 475 | 0 |
| **Total** | | **6832** | **1461** | **5331** | **40** |

By class:
- **A:** 519 todo, of which 440 (85%) are claimed.
- **B:** 306 todo, of which 236 (77%) are claimed.
- **C:** 6007 todo, of which 785 are claimed.

The value-type targets named in the brief are already covered by open PRs:
- IntRect/FloatRect/etc., FloatQuad, AffineTransform and most of Color are implemented on main.
- TransformationMatrix leftovers, the TransformOperation family, FilterOperations, DisplayList items, ISO boxes, PrintStream, number formatting, atoms, JSON and frontend events, SharedBuffer, Pasteboard data, FileHandle, MIME cache, Length, StyleColor, CSS colour parsing, TextEncoding, CacheValidation, CSP and UserContentURLPattern all have open PRs.

## 3. Claims summary

- 236 open PRs touch NKWebKit. **158 of them claim 1461 distinct todo stubs**, and 254 stubs are claimed by more than one PR.
- Largest claimants:

| PR | Stubs | Area |
|---|---:|---|
| #22557 | 105 | DisplayList |
| #18395 | 101 | TransformOperation + TransformationMatrix |
| #23061 | 101 | Inspector backend dispatchers |
| #23755 | 85 | DOM, graphics, network |
| #22689 | 74 | JSON, frontend events, atoms |
| #22482 | 66 | ISO boxes |
| #23475 | 64 | |
| #22680 | 64 | Inspector |
| #22556 | 60 | DisplayList |
| #24965 | 51 | DisplayList paths, Path |
| #26752 | 51 | SharedBuffer, Pasteboard |
| #23860 | 47 | |
| #22481 | 47 | |
| #25549 | 47 | |
| #22674 | 45 | |
| #23468 | 39 | |
| #28452 | 39 | |
| #16510 | 34 | FilterOperations |
| #24980 | 33 | |
| #14946, #14947, #14948 | 32 each | PrintStream |

- Old, stacked duplicates: #14918, #14919 and #14920 (atoms), and #14946, #14947 and #14948 (PrintStream).
- PR #13486 has a merge base whose NKWebKit tree predates the module; it claims nothing.
- Every PR head was measured; `progress.py` succeeded on all 236.

## 4. Hot files

Counts are open PRs that edit each file (lines added / deleted in total):

| PRs | +/− | File |
|---:|---|---|
| 160 | +35083 / −8062 | `Export.cpp` |
| 137 | +8727 / −1370 | `include/InventoryExports.hpp` |
| 79 | +101 / −0 | `libSceNKWebKit.hpp` (include list) |
| 53 | +12 / −637 | `include/LegacyExports.hpp` |
| 30 | +158 | `include/WebKitValueExports.hpp` |
| 27 | +375 | `include/WtfExports.hpp` |
| 23 | +3800 / −121 | `src/WtfString.cpp` |
| 22 | +3422 | `tests/Wtf.cpp` |
| 20 | +176 / −27 | `src/Configuration.hpp` (host C-API objects) |
| 17 | | `src/Types.hpp` |
| 15 | | `include/Api.hpp` |
| 13 | | `src/WtfStringAbi.hpp` |
| 12 | | `CMakeLists.txt` |
| 7 | | `src/WtfSystem.cpp` |
| 7 | | `tests/Base.cpp` |
| 4 | | `src/WebCoreTypes.hpp`, `src/ConstantExports.cpp` |

Rules for chunks:
- **Delete only** in `Export.cpp`, `include/LegacyExports.hpp` (prototypes of the older 3.20 stubs) and `include/InventoryExports.hpp` (prototypes of the additional stubs).
- Do **not** add includes to `libSceNKWebKit.hpp`; put new headers in `include/<Chunk>Exports.hpp` and include them from the new `.cpp`.
- Do not edit `Configuration.hpp`, `Types.hpp`, `WtfStringAbi.hpp`, `WebCoreTypes.hpp`, `CMakeLists.txt` or `tests/Wtf.cpp`. CMake globs `src/*.cpp`, so new source files need no CMake edit. New tests go in new `tests/<Chunk>.cpp` files.
- Every stub also has a NID row in `docs/dev/debt/libSceNKWebKit.md` (for example `_ZN3WTF8CollatorC1EPKcb | 8DP3Cufk2xw` at line 1567). Remove those rows through a fragment in `docs/dev/debt/changes/`, not by editing the file directly.

## 5. Ranked chunks

### K1: WTF ICU collation and text break iterators + JSC CachePayload (21) [B; layouts derivable from the locally pinned WTF/JSC source]

**Members:**
- `WTF::Collator`: constructor ×2, destructor ×2, `collate(StringView, StringView)`, `collateUTF8`
- `WTF::createIterator(StringView)`
- `WTF::NonSharedCharacterBreakIterator`: constructor ×2, destructor ×2
- `WTF::wordBreakIterator`, `sentenceBreakIterator`, `isWordTextBreak`
- `WTF::TextBreakIteratorCache::singleton`
- `JSC::CachePayload`: `makeEmptyPayload`, `makeMallocPayload`, `makeMappedPayload`, move constructor ×2, destructor

All prototypes are in `InventoryExports.hpp`. No open PR claims or mentions any of them.

**Files to create:**
- `src/WtfCollator.cpp`, `src/WtfTextBreakIterator.cpp`, `src/JscCachePayload.cpp`
- `include/WtfCollatorExports.hpp`, `include/WtfTextBreakIteratorExports.hpp`, `include/JscCachePayloadExports.hpp`
- `tests/WtfCollator.cpp`, `tests/WtfTextBreakIterator.cpp`, `tests/JscCachePayload.cpp`

**Existing models reused:**
- `src/WtfStringAbi.hpp` and `src/WtfTextAbi.hpp` for the 16-byte `StringView`.
- The `src/SmartReplace.cpp` pattern of calling existing libSceIcu `*_nid_postfix` exports (`u_isUWhiteSpace_nid_postfix`, `u_charType_nid_postfix`): use `ucol_open`, `ucol_strcoll`, `ucol_strcollIter`, `ubrk_open`, `ubrk_setText`, `uiter_setString`/`uiter_setUTF8` and so on through libSceIcu in the same way.
- `src/WtfMemoryTypes.hpp` (`MappedFileData`, already used by `WtfSystem.cpp`) and `fastMalloc`/`fastFree` exports for `CachePayload`.

**Pinned source (local):**
- `Source/WTF/wtf/unicode/Collator.h` (ICU branch: `char* m_locale; bool m_shouldSortLowercaseFirst; UCollator* m_collator`)
- `Source/WTF/wtf/unicode/icu/CollatorICU.cpp` (built: `WTF/wtf/CMakeLists.txt:570`)
- `Source/WTF/wtf/text/TextBreakIterator.{h,cpp}` (`NonSharedCharacterBreakIterator` at h:354, `TextBreakIteratorCache` at h:138, `wordBreakIterator`, `sentenceBreakIterator` and `isWordTextBreak` at h:227–230)
- `Source/WTF/wtf/text/TextBreakIteratorInternalICU.h`, `text/icu/TextBreakIteratorICU.h`
- `text/unix/TextBreakIteratorInternalICUUnix.cpp` (PlayStation, `PlatformPlayStation.cmake:20`)
- `Source/JavaScriptCore/runtime/CachePayload.{h,cpp}` (`Variant<MappedFileData, std::pair<MallocPtr<uint8_t>, size_t>>`)

**Risks:**
- The ICU objects come from libSceIcu, so guests must be able to hand them back unchanged: return guest-visible `UBreakIterator*`. The project has no measurement of the console's ICU version (the same note already exists for SmartReplace).
- `NonSharedCharacterBreakIterator` uses a process-wide atomically exchanged cached iterator.
- `TextBreakIteratorCache::singleton()` returns an object whose inline `take`/`put` run in guest code. The inline `Vector<TextBreakIterator, 2>` with Variant layout must be pinned with `static_assert`; this is the riskiest member and can be dropped, leaving 20.
- The collator's default locale goes through `currentSearchLocaleID()` / `defaultLanguage()` (`LanguagePlayStation.cpp`, local).
- `makeMappedPayload` and the destructor unmap memory that the guest's `MappedFileData` owns. Use the existing WtfSystem unmapping, not host `munmap`.

### K2: WebCore value-object leftovers (38) [B; layouts derivable from pinned WebCore, which must be fetched first]

**Members:**
- `Gradient` ×7: `create(Variant<Linear,Radial,Conic>&&)`, `addColorStop`, `setSortedColorStops`, `setSpreadMethod`, `setGradientSpaceTransform`, destructor ×2
- `Pattern` ×4: `create(Ref<Image>&&, bool, bool)`, `setPatternSpaceTransform`, destructor ×2
- `DisplayList::PutImageData` ×7: constructor ×4, destructors D0/D1/D2
- `GraphicsLayerTransform` constructor ×2
- `HitTestLocation` default constructor ×2 and copy constructor ×2
- `WebCore::Animation` constructor/destructor ×4
- `KeyframeValueList::insert`
- `PasteboardImage` constructor/destructor ×4
- `SecurityOrigin::create(String, String, Optional<uint16_t>)`, `SecurityOrigin::canAccessStorage`
- `MIMETypeRegistry::supportedMediaMIMETypes`, `supportedNonImageMIMETypes`, `systemPreviewMIMETypes`

Prototypes: 24 in `LegacyExports.hpp`, 14 in `InventoryExports.hpp`. No member class has an open claimant.

**Split option:** if 38 is too many, split into K2a (Gradient, Pattern, PutImageData, GraphicsLayerTransform, HitTestLocation, Animation, KeyframeValueList: 29) and K2b (PasteboardImage, SecurityOrigin, MIMETypeRegistry: 9).

**Files to create:**
- `src/WebCoreGradient.cpp`, `src/WebCorePattern.cpp`, `src/DisplayListPutImageData.cpp`
- `src/GraphicsLayerTransform.cpp`, `src/WebCoreAnimationData.cpp`, `src/HitTestLocationLifetime.cpp`
- `src/PasteboardImage.cpp`, `src/SecurityOriginCreate.cpp`, `src/MimeTypeLists.cpp`
- A matching `include/*Exports.hpp` and `tests/*.cpp` for each.

**Existing models reused:**
- `src/DisplayListItemAbi.hpp` and `src/DisplayListItem.cpp` (Item/DrawingItem with vtable and type)
- `src/WebCoreTypes.hpp` (`AffineTransform`, 16-byte-aligned `TransformationMatrix`, `Color`)
- `src/WebCoreGeometry.cpp`
- `include/HitTestLocationExports.hpp` (FloatPoint constructor and destructor already done)
- `src/SecurityOrigin.cpp`, `SecurityOriginFromString.cpp`, `SecurityOriginAccess.cpp`
- `src/Mime.cpp` (25 `MIMETypeRegistry` functions already done)
- `Pasteboard::write(PasteboardImage const&)` (done)
- The libcairo dependency for the Gradient/Pattern platform caches

**Pinned source (to fetch):**
- `Source/WebCore/platform/graphics/{Gradient,Pattern}.{h,cpp}`, `platform/graphics/cairo/{GradientCairo,PatternCairo}.cpp`
- `platform/graphics/displaylists/DisplayListItems.{h,cpp}`, `html/ImageData.{h,cpp}`
- `platform/graphics/GraphicsLayerTransform.{h,cpp}`, `platform/graphics/GraphicsLayer.{h,cpp}` (KeyframeValueList, AnimationValue)
- `rendering/HitTestLocation.{h,cpp}`, `platform/animation/Animation.{h,cpp}`, `platform/Pasteboard.h`
- `page/SecurityOrigin.{h,cpp}`, `page/SecurityOriginData.cpp`
- `platform/MIMETypeRegistry.cpp`, `platform/playstation/MIMETypeRegistryPlayStation.cpp`

**Risks:**
- `Gradient`'s `Variant` storage and its cairo pattern cache must match the pinned layout.
- `Pattern` holds `Ref<Image>` and `PutImageData` holds `Ref<ImageData>`. Dropping the last reference has to run guest destructors: Image is virtual; ImageData owns a `Uint8ClampedArray`, i.e. a JSC ArrayBuffer.
- `KeyframeValueList` keeps `unique_ptr<AnimationValue>` with virtual destructors and inserts in key-time order.
- `supportedMediaMIMETypes` may consult registered media engines. If the pinned code reaches `MediaPlayer`, throw and record it in debt instead of returning a partial list.
- `systemPreviewMIMETypes` may be compiled only under `USE(SYSTEM_PREVIEW)`. Verify at the pin.
- `SecurityOrigin::create(protocol, host, port)` must reuse the existing SecurityOrigin object model from `SecurityOrigin.cpp`; do not duplicate it.

### F1: blocked until #23056 merges. AuthenticationChallenge(Base) lifecycle + `ResourceResponseBase::syntheticRedirectResponse` (15) [B]

`AuthenticationChallenge` ×9 and `AuthenticationChallengeBase` ×5 copy a `ResourceResponse`. Its constructor, copy constructor, destructor and assignment are all claimed by **#23056**; #20771 claims other `ResourceResponseBase` members.

- Model: `include/AuthenticationChallengeExports.hpp`, plus the existing `ProtectionSpaceBase` and `Credential` models.
- Pinned source: `platform/network/AuthenticationChallengeBase.{h,cpp}`, `platform/network/curl/AuthenticationChallenge.h`, `curl/AuthenticationChallengeCurl.cpp`.
- New file: `src/AuthenticationChallengeLifetime.cpp`.

### F2: blocked until #23084 merges. TextResourceDecoder + built-in encodings (10) [B]

- `TextResourceDecoder` ×6
- `UTF8Encoding`, `WindowsLatin1Encoding`, `newTextCodec`, `decodeURLEscapeSequences`

All of these need the `TextEncoding` model that **#23084** (`src/TextEncoding.cpp`, `TextEncodingAbi.hpp`) claims.

- Pinned source: `loader/TextResourceDecoder.{h,cpp}`, `PAL/pal/text/{TextEncoding,TextEncodingRegistry,TextCodecUTF8,TextCodecLatin1}.{h,cpp}`.

### Not chunked

**X: leave to the claimant (34).** These are unclaimed members of classes an open PR is already modelling:

| Members | Claimant |
|---|---|
| `PerspectiveTransformOperation::blend`/`dump` | #27722 |
| `Blur`/`DropShadowFilterOperation::blend` | #16510 |
| `FillRectWithGradient` destructors | #23755 |
| `ISOWebVTTCue::parse`/D0 | #27724 |
| `CSSParser` ×5 | #28183 |
| `MIMETypeCache` ×6 | #26441 |
| `SharedBuffer::decoder`/`tryCreateArrayBuffer` | #20326, #22674, #25549, #26752 |
| `StorageMap` ×3 | #28452 |
| `GraphemeClusters::Iterator` ×5 | #23755 |
| `ConsoleMessage` frontend ×2 | #23475, #23755, #28452 |
| `HeapFrontendDispatcher::trackingStart` | #22689 |
| `MediaTime::toJSONObject` | #22937 |

**X2: mixed (22).** These are free functions:
- They depend on a claimed model: `AtomStringTable` destructors (atom-table PRs); `updateRedirectChainStatus` (lives in `CacheValidation.cpp`, which #19830 and #20771 add) and `validateCrossOriginResourcePolicy` (`CrossOriginAccessControl.cpp`; needs the claimed `ResourceResponse` model); `cssValueKeywordID` and `strictCSSParserContext` (#28183 adds `CSSNameTables.hpp`).
- Or they need engine state: `collect`/`verifyVaryingRequestHeaders` (cookies), `FormData` ×4, `printInternal(CodeBlock*)`, `CSSParserContext(Document&)`.
- Or they need a separate model each: the five `operator<<(TextStream&, EventRegion/FilterEffect/ImageData/StickyPositionViewportConstraints/TimingFunction)` dumps.

**P: partial implementations (40, unclaimed).** These are already implemented except for a branch that reaches `NotImplemented`:
- `TranslateTransformOperation` (calculated Length)
- `BasicFilterOperations` (guest read/write failure)
- `SecurityOrigin` ×4, `ResourceRequest` ×3, `TreeWalker`, `SQLite`, `DragImage`, `UserGestureIndicator`, and others

Finishing them needs a `CalculationValue` model or a policy decision. They are not chunk material.

## 6. Totals

- **Can be done now, faithfully:** **59 functions in 2 chunks**: K1 (21) and K2 (38, or K2a 29 + K2b 9). K2 first needs the pinned WebCore files fetched into the sparse clone.
- **After two open PRs merge:** **+25** (F1 15 after #23056, F2 10 after #23084).
- **Behind one shared foundation:**
  - **S1, the generated `WebCore::Settings` layout: +73.** This covers `Settings` (56), `InspectorFrontendClientLocal::Settings` (4) and `WKBundleSet*` preferences (13). None of the 73 is claimed; #27747 claims one `SettingsBase.cpp` partial and adds `tests/SettingsBase.cpp`, so coordinate with it. Build the foundation from `page/Settings.yaml` + `Scripts/GenerateSettings.rb` + `Scripts/SettingsTemplates/Settings.h.erb` with the PlayStation feature flags, pinned with `static_assert`.
    - Realistically about 40–50 of the 73 are pure getters and setters. Setters with side effects (`setImagesEnabled`, `setUsesBackForwardCache`, and the like) call into `Page`/`Frame` and stay C.
    - The 8 `SettingsBase.cpp` partials also depend on this foundation.
  - **S2 (alternative), host C-API client tables: +29** `WK*Set*Client` and provider setters. This would need new fields on host objects in `src/Configuration.hpp`, a hot file with 20 PRs, so S1 is the better foundation.
- **Everything else is C:** about 5200 unclaimed stubs, needing a live DOM, loader, JSC engine, compositor, media or network stack, or unknown NIDs (475).

## 7. Notes for implementing agents

- Run `python3 tools/pr_overlap.py --names <function>` per function before starting. It uses the `gh` API, so I did not run it here; this scan used locally fetched `refs/prs/*`.
- Stubs are `int APS5_VABI name()` placeholders. Replace each with the real prototype in a new `src/*.cpp`, then delete the stub and its prototype in `LegacyExports.hpp` or `InventoryExports.hpp` (deletion only).
- Record each layout as "source-derived, not console-measured" with `static_assert`s and pinned-source links at `80f77e94`, as `WtfStringAbi.hpp` and `SecurityPolicy.cpp` do.
- A copied WebKit licence header goes verbatim at the top of the file, with the pinned link (see `TranslateTransformOperation.cpp`).
