## Summary
`GuestLocale::IosBase` (`core/libs/prx/libc/include/GuestLocale.hpp`) is the model every unversioned (`std::`, not `std::__sce_v2::`) facet export uses for its `ios_base&` argument. Its `static_assert`s (`GuestLocale.hpp:391-397`) pin a 0x40 layout (state 0x10, precision 0x1c, width 0x20, storage 0x28, callbacks 0x30, locale 0x38), but no debt entry or commit cites a reading for the fields from 0x1c onward. Those offsets disagree with the measured versioned `ios_base` and with Dinkumware's member order. If Sony's old ABI has the same layout as v2, the old-ABI facets read the wrong slots for precision, width, the iword/pword array, callbacks and the locale.

## Evidence

| Member (Dinkumware `ios_base`) | Measured v2 (`SceV2IosBase`) | Main's old-ABI `IosBase` |
| --- | --- | --- |
| vtable | 0x00 | 0x00 |
| `_Stdstr` | 0x08, 64-bit | 0x08, 64-bit |
| `_Mystate` | 0x10 | 0x10 |
| `_Except` | 0x14 | 0x14 |
| `_Fmtfl` | 0x18, 32-bit | 0x18, 32-bit |
| `_Prec` (`streamsize`) | **0x20, 64-bit** | **0x1c, 32-bit** |
| `_Wide` (`streamsize`) | **0x28, 64-bit** | **0x20, 32-bit** |
| `_Arr` | **0x30** | **0x28** (`storage`) |
| `_Calls` | **0x38** | **0x30** |
| `_Ploc` | **0x40** | **0x38** |
| size | 0x48 | 0x40 |

Sources for the v2 column:
- `docs/dev/debt/libc.md:380`: the 13.60 measurement of `_Stdstr` at 0x08 via `_Addstd`. It agrees with both models on 0x00–0x18 and says nothing about 0x1c onward.
- `docs/dev/debt/libc.md`, "std::__sce_v2 resetiosflags, setiosflags, setbase and setprecision": measured from the `libc.prx` bundled with PPSA03671 v01.001.005. The setters change "the 32-bit flags at 0x18 or the 64-bit precision at 0x20".
- `docs/dev/debt/libc.md`, "std::__sce_v2 ios_base and streams": measured from PPSA28416's `libc.prx` (J03848509). The object is 0x48 bytes, with node lists at 0x30/0x38 and the locale at 0x40.
- Dinkumware declares `_Stdstr`, then `_Mystate, _Except, _Fmtfl, _Prec, _Wide, _Arr, _Calls, _Ploc` ([crt.vc12 `xiosbase` L519, L616-L623](https://github.com/ganboing/crt.vc12/blob/f1d47126bf13d1c9dccaa6c53b72217fd0474968/src/xiosbase#L616-L623)), with `streamsize` 64-bit on x86-64. Under the Itanium ABI that gives exactly the v2 column.

The two models agree on 0x00–0x18: state, exceptions and flags.

## Affected code
The unversioned exports that read `IosBase::precision`, `width`, `storage`, `callbacks` or `locale`:
- `core/libs/prx/libc/src/LocaleSupport.cpp`: 6 reads (3 in the old-ABI `num_put`/`num_get`/`time_put` helpers, 3 in `_ZNSt8ios_baseD2Ev` at lines 1212-1213), plus the writers `_ZSt4setwi` and `_ZSt12setprecisioni` (`SetStreamWidth`/`SetStreamPrecision`, lines 1217-1236), which store 32-bit values at 0x20 and 0x1c.
- `core/libs/prx/libSceLibcInternal/NumGet.cpp` (3), `NumPutField.cpp` (1) and `TimeGetFields.cpp` (2).

If the v2 layout also holds for the old ABI:
- `stream->locale` reads `_Calls`.
- `stream->width` reads the low half of `_Prec`.
- `stream->precision` reads the four padding bytes after `_Fmtfl`.

So old-ABI formatted output would use the wrong locale, width and precision for any title-built stream. The tests don't catch this, because they build `IosBase` objects themselves.

## What would settle it
A static reading of any unversioned `ios_base` member that touches these fields, from a bundled `libc.prx` or `libSceLibcInternal.sprx`, would settle the layout:
- `std::ios_base::_Init`, `copyfmt`, `_Ios_base_dtor`, or the unversioned `_ZSt12setprecisioni`/`_ZSt4setwi`;
- the offsets they use for `_Prec`, `_Wide`, `_Arr`, `_Calls` and `_Ploc`.

If they match v2:
- replace the existing 0x40 `static_assert`s with the 0x48 layout;
- fix the readers and writers above;
- record the reading in `docs/dev/debt/libc.md`.

The same reading also unblocks `basic_ios::init` and `ostream::sentry`, whose `basic_ios` members start right after `ios_base`.
