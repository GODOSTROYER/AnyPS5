# Scout: libSceLibcInternal, libSceUserService, libSceSystemService, libSceNpCppWebApi

Checkout `/home/user/AnyPS5` at upstream main `184c5100c1` (read-only, untouched). Per-stub lists: `scout/libc-services/chunks.txt` (one stub per line: chunk, class, demangled, file:line, mangled, PRs touching the same file).

## Method

- **Touching PRs.** I ran `git diff --name-only origin/main...refs/prs/N -- core/libs/prx/<4 libs>` fresh for open PRs up to about #24343. For the rest I used the cached per-PR file lists in `scout/prfiles`; on the range where both exist, the two give identical results. The 189 PRs whose cached list was empty were rescanned and touch none of the four libraries. Result: 39 PRs touch LibcInternal, 14 UserService, 11 SystemService and 8 NpCppWebApi.
- **Claims.** I ran `tools/progress.py --root` on each PR head and on its merge base, using `claimcmp.py` adapted from `icu/claimcmp2.py`. A stub counts as claimed when the PR implements it, removes or renames it, or changes its body.
  - One fix to the ICU tool: a stub missing from a stale merge base is compared with main's body instead of counting as "touched". Without the fix, #13486 alone falsely claimed 144 LibcInternal stubs.
  - Raw results: `scout/libc-services/claims.jsonl` and `claimed.json`.
- **NID names.** Opaque `Inventory_*`, `Pending*` and `Unknown*` stubs were resolved through their `APS5_EXPORT` NIDs against the cached aerolib (188 of 194 in LibcInternal). Done exports in libc and LibcInternal were checked for C1/C2 and D1/D2 aliases.
- **"Partial" stubs.** These have a real body, but progress still counts them as todo because a guard (null or unreadable guest pointer, unmeasured argument range, foreign app ID) calls `NotImplemented_nid_no_patch`. They are not new-work candidates: the guard exists because console behaviour is unknown. Examples: `Inet.cpp:86/158/223/285`, `TimeGetFields.cpp:862-950` via `RequireArgument` at `TimeGetFields.cpp:23`, and `Filebuf.cpp:35-51` via `FilebufStream_nid_no_patch` at `Filebuf.cpp:20`.

## Counts

| Library | Pending | Claimed | Unclaimed | A | B | B/C | C |
| --- | --- | --- | --- | --- | --- | --- | --- |
| libSceLibcInternal | 403 | 187 | 216 | 8 | 107 | 20 | 81 (37 partial) |
| libSceUserService | 651 | 497 | 154 | 0 | 0 | 0 | 154 (3 partial) |
| libSceSystemService | 471 | 17 | 454 | 0 | 0 | 0 | 454 (31 partial) |
| libSceNpCppWebApi | 338 | 228 | 110 | 0 | 81 | 29 | 0 (all 110 partial, shared helpers) |

### Claiming PRs

- **LibcInternal:**
  - #25573 (facet construction and stream runtime): 91.
  - #18135 (moneypunct model): 32.
  - #17746 (num_put do_put/put): 24.
  - #24583 (Quad): 6.
  - #13486: 5.
  - #13778: 4. #22462: 4. #24880: 4.
  - #14834: 3. #27697: 3. #28312: 3.
  - #27885: 2. #23809: 2.
  - #24748, #24882, #24905, #24907, #24911, #27536, #27682: 1 each.
- **UserService:**
  - #14829 (reconciles provisional signatures) only changes the bodies of 482 stubs; it implements none of them. I still count them as claimed, because any separate implementation would conflict with it.
  - #27189: 13. #9828: 2. #25500: 3. #25493: 2.
- **SystemService:**
  - #17144: 7.
  - #14202: 3. #27629: 3.
  - #17090: 2. #27626: 2.
  - #27751: 1. #28309: 1.
- **NpCppWebApi:**
  - #16018 and #16052: 223 implemented plus 4 touched each (the same set).
  - #21551: 1.

## libSceLibcInternal

### A: existing models cover it (8)

- **`numpunct<char>` duplicates (5):** `InventoryExports.cpp:613`, `:623`, `:628`, `:633`, `:638`. They are the same symbols that libc already implements, so they can forward to:
  - `LocaleSupport.cpp:2473` (`_Init`)
  - `:2489` (`C1(_Locinfo)`)
  - `:2481` and `:2485` (`C1`/`C2(size_t)`)
  - `:2454` and `:2493` (named)

  Same family as #28312 and #27697, which claim the `InventoryExports6.cpp` copies and the destructors.
- **`num_put<wchar_t>::num_put(size_t)` C1/C2 (2):** `InventoryExports.cpp:523`, `:528`. They mirror the done `C2(_Locinfo)` at `NumPutField.cpp:133`, with the classic locinfo.
- **`filesystem::_Equivalent` (1):** `Export.cpp:217`. It uses the `_Stat`/`_Lstat` model in `Filesystem.cpp:6-14`.

### B: needs a model derivable from public Dinkumware sources (107)

The Dinkumware reference tree is the one the debt doc cites at `docs/dev/debt/libSceLibcInternal.md:5` (xtos `Crt/stl`). Before starting, confirm that the C-library files are actually in that tree.

- **L1, formatted I/O engine (25).** `_Printf`, `_Scanf`, `_Putfld`, `_Putstr`, `_Puttxt`, `_Ldtob`, `_Litob`, `_Genld`, `_Getfld`, `_Getfloat`, `_Getint`, `_Getstr` and `_Skip`, plus the `_W` variants.
  - Locations: `Export.cpp:744-1160` and `InventoryExports2.cpp:24-153`.
  - Every one is a parameterless `int` placeholder, so signatures and the `_Pft`/`_Sft` layouts must come from Dinkumware `xstdio.h`/`xwstdio.h`.
  - `_Printf` and `_Scanf` are callback engines that do not depend on FILE.
- **L4, stream runtime leftovers (27).**
  - `basic_filebuf` `overflow`, `underflow`, `uflow`, `seekoff`, `seekpos`, `setbuf`, `imbue` and destructors, for char and wchar_t.
  - `basic_ios::init` ×2, `ostream::sentry` ctor/dtor ×4 and `ios_base::clear`.
  - The FILE* at `+0xa8` is already modelled (`Filebuf.cpp:20`). However, `GuestLocale.hpp:182-206` has two `IosBase` layouts (`IosBase` and `SceV2IosBase`), so the layout per SDK version must be settled first.
  - Same family as #25573, which implements `_Endwrite` and removes `pbackfail` and `sync`.
- **L3a/L3b, money facets (43).**
  - `_Mpunct` `_Init`/ctors/dtor, the remaining `moneypunct` ctors/dtors/`_Getcat`, `money_get::do_get`/`_Getmfld` and `money_put::do_put`/`_Putmfld`.
  - Locations: `Export.cpp:136-335`, `InventoryExports.cpp:54-330` and `InventoryExports6.cpp:196,411`.
  - These need the moneypunct layout that #18135 introduces, so start after #18135 merges.
- **L5-B, locale leftovers (12).**
  - `codecvt<wchar_t,char,_Mbstatet>` `do_in`, `do_out`, `do_length` and `do_unshift` (`Err.cpp:275-311`). This depends on the 16-bit wchar_t multibyte model.
  - `locale::_Locimp::_Makeloc`/`_Makewloc`/`_Makexloc` and `_Setgloballocale` (`InventoryExports.cpp:265-285`); #25573 touches `_Locimp`.
  - `num_get::_Getffldx` ×2 (`Err.cpp:336`, `:360`).
  - The four-size-argument `num_put::_Fput` ×2 (`Err.cpp:383`, `:473`). This is the older Dinkumware signature; the other two `_Fput` overloads are claimed by #24907 and #24911.

### B/C (20)

**L2: FILE and locale-file internals.** `_Fopen`, `_Foprep`, `_Frprep`, `_Fwprep`, `_WFrprep`, `_WFwprep`, `_Fgpos`, `_Fspos`, `_Fofind`, `_Fofree`, `_Closreg`, `_Fac_tidy`, `_Getcloc`, `_Locsum`, `_Locterm`, `_Locvar`, `_Makeloc`, `_Makestab`, `_Makewct` and `_Readloc`.

The libc FILE is host-backed: `FileStream`, with the host `std::FILE*` at +256 (`libc/include/FileStream.hpp`). The Dinkumware buffer-pointer semantics of `_Frprep`/`_Fwprep` do not map onto it. Only `_Fgpos`/`_Fspos`/`_Fofind`/`_Fofree` map naturally onto the registry. The locale-file reader needs the `_Linfo` file format.

### C (81)

- **Heap, malloc and mspace (26):**
  - `sceLibcHeap*`, `sceLibcPafMspace*`, `sceLibcMspace*`
  - `malloc_*` and `_malloc_*`
  - `sceLibcInternalMemory*`, `PrimitiveMallocStats*`, `SetMallocCallback`
- **Atomics (5):** the four `__atomic_*_n` exports and `__std_atomic_notify_multi_direct`. Their signatures are unknown.
- **Other single stubs:** `backtrace_game`, `clock_1700`, `__srefill`, and `_Fail_s`/`_Nnl`/`_Save_state`/`_Restore_state`.
- **Unresolved NIDs (6):** `InventoryExports.cpp:1087-1112`.
- **Partial (37):**
  - inet ×4
  - `_Atan`/`_Erfc` ×6, which throw outside measured arguments
  - `_Stoflt` ×4
  - `posix_spawn` ×2
  - `time_get<wchar_t>` and `time_put` guarded constructors ×16
  - `filebuf` `_Lock`/`_Unlock`/`sync` ×5

## libSceUserService: nothing to implement now

Of the 154 unclaimed stubs, all are C:

- **99 unknown-NID inventory entries**, in `InventoryExports.cpp` (35) and `Inventory1360Exports.cpp` (66). The debt doc (`libSceUserService.md:21`) says names, signatures and behaviour are unverified.
- **40 PS4-era settings in `LegacyExports.cpp`.** `libSceUserService.md:154` says the signatures are unverified. They cover the FileBrowser/FileSelector sort and filter settings, Ime*, Theme* and ShareDailymotion*.
- **13 named functions in `Export.cpp`.**
  - `Login`, `Logout`, `DestroyUser`, `SetForegroundUser`, `IsKratosUser`, `GetKratosPrimaryUser` and `IsUserStorageAccountBound` need the account backend (`libSceUserService.md:16-17`, `:147-148`).
  - `GetEvent`/`GetEventVsh` are partial: they throw when the output copy fails (`:160`).
  - The rest have unknown signatures.

The existing getters return values measured on a 13.60 console (`libSceUserService.md:163`). No public source gives defaults for the remaining settings, and SharpProspero, OpenOrbis and shadPS4 do not establish console values.

## libSceSystemService: nothing to implement now

All 454 unclaimed stubs are C. By prefix:

- ShellCoreUtil: 223
- sceSystemService: 80
- LncUtil: 73
- unknown NIDs: 28
- SystemStateMgr: 26
- CsbMgr: 10
- CoredumpSequence: 6
- ReportSequence: 5
- SystemModal: 2
- ShellCoreutil: 1

These are shell, launcher and state-manager services with no AnyPS5 model. The debt doc (`libSceSystemService.md:89`) says "unreviewed argument lists and service behavior remain unresolved". The existing model answers only for the running title (`:61-66`). The 31 partial stubs are either forwarders to LncUtil stubs or guarded answers for the running title; they become done only when their LncUtil target does.

## libSceNpCppWebApi: an existing model covers all 110, through shared helpers

All 110 unclaimed stubs are `Common::Vector<T>` members: `begin`/`end` ×46, `size`/`empty`/`operator[]` ×35, and `pushBack`/`copyFrom`/`reserve` ×29.

Each one is already a one-line call into a shared helper, at `Export.cpp`:

- `HostVectorElement`: 2064
- `VectorPushBackIntrusivePtr`: 2073
- `IntrusiveVectorElements`: 2112
- `HostVectorBody`: 2124
- `HostVectorBegin`: 2170

The helpers throw for title-owned (native or adopted) bodies, and that throw is what keeps every one of these stubs todo. The fix is to read the measured native inline layout in the helpers, so the per-function work is mechanical. That layout is begin 0x18, end 0x28, refcount 0x30, with 0x18-byte `IntrusivePtr` elements (`libSceNpCppWebApi.md:33-34`). One measured layout covers every `IntrusivePtr<T>` instantiation, because the template does not depend on the element type.

- **N1 (81, B):** `begin`, `end`, `size`, `empty` and `operator[]`.
- **N2 (29, B/C):** `pushBack`, `copyFrom` and `reserve` also need the `LibContext` mspace allocator, which is unverified (`libSceNpCppWebApi.md:30-31`).

Risk: #16052 rewrites `Export.cpp` (+952/-503), so coordinate with it or wait for it to merge.

## Ranked chunks (each in new files; lists in chunks.txt)

| Rank | Chunk | Count | Class | Source to follow | Overlap notes |
| --- | --- | --- | --- | --- | --- |
| 1 | L5 locale/facet leftovers | 20 | 8 A + 12 B | libc `LocaleSupport.cpp:2454-2497`, `NumPutField.cpp:133`, `Filesystem.cpp`, Dinkumware xlocale/xlocnum | numpunct family: #28312, #27697; `_Locimp`: #25573 |
| 2 | L1 formatted-I/O engine | 25 | B | Dinkumware `xstdio.h`, xprintf.c, xscanf.c, xputfld.c, xgetfld.c, xldtob.c, xlitob.c, xgenld.c | none claim; `Export.cpp` and `InventoryExports2.cpp` are edited by #25573, #18135, #27682 and others |
| 3 | N1b Vector size/empty/[] | 35 | B | inline layout in `libSceNpCppWebApi.md:33-34`, helpers at `Export.cpp:2064-2200` | #16052 and #16018 rewrite `Export.cpp` |
| 4 | N1a Vector begin | 24 | B | same | same |
| 5 | N1c Vector end | 22 | B | same | same |
| 6 | L4 stream runtime leftovers | 27 | B | Dinkumware fstream/istream/ostream, `Filebuf.cpp:20` | after or with #25573 |
| 7 | L3a moneypunct/_Mpunct construction | 27 | B | Dinkumware xlocmon | after #18135 |
| 8 | L3b money_get/put do_* and _Getcat | 16 | B | Dinkumware xlocmon | after #18135 and #25573 |
| 9 | N2 Vector pushBack/copyFrom/reserve | 29 | B/C | layout plus `LibContext` allocator (unverified) | #16052 |
| 10 | L2 FILE and locale-file internals | 20 | B/C | Dinkumware xfopen/xfrprep/xreadloc; conflicts with host-backed FileStream | none |

UserService and SystemService have no chunks: everything unclaimed is C.
