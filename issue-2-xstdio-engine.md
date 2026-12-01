## Summary
The 25 exports of libSceLibcInternal's internal formatted-I/O engine stay parameterless `NotImplemented` placeholders:
- `_Printf`, `_Scanf`, `_Putfld`, `_Putstr`, `_Puttxt`, `_Ldtob`, `_Litob`, `_Genld`, `_Getfld`, `_Getfloat`, `_Getint`, `_Getstr`, `_Skip`;
- their `_W` forms (`Export.cpp`, `InventoryExports2.cpp`).

They take guest-owned print and scan state structs (`_Pft`, `_Sft`, and the wide forms) and `va_list` pointers. Their layouts and argument lists can't be pinned from any source the project accepts, so implementing them now would mean guessing a memory layout that titles share with the module.

## What was checked
- The cited [xtos `Crt/stl`](https://github.com/dorpxtos/xtos/tree/8a9c9ff53a9cff0223fa4ef437236ad72f9482ff/Crt/stl) tree (135 files) has MSVC STL support code only; there is no `xstdio.h`, `xprintf.c` or `xscanf.c`.
- The cited [crt.vc12](https://github.com/ganboing/crt.vc12/tree/f1d47126bf13d1c9dccaa6c53b72217fd0474968/src) has Dinkumware's math and conversion files but none of these.
- Public copies exist: [vocho/openqnx `xstdio.h`](https://github.com/vocho/openqnx/blob/cc95df3543a1c481d4f8ad387e29f0d1ff0c87fe/trunk/lib/c/inc/xstdio.h) with [`xprintf.c`](https://github.com/vocho/openqnx/blob/cc95df3543a1c481d4f8ad387e29f0d1ff0c87fe/trunk/lib/c/stdio/xprintf.c), and the 1992 book code in [wuzhouhui/c_standard_lib `XSTDIO.H`](https://github.com/wuzhouhui/c_standard_lib/blob/e11548ad943686d303f0029d71ac2526d8b39cc5/_HEADERS/XSTDIO.H). They disagree on the `_Pft` members and on `_Putfld`'s return type (`int` vs `void`), and nothing ties Sony's module to either one.

## What would settle it
A static reading of `libSceLibcInternal.sprx`, or of a title-bundled `libc.prx`, for:
1. `_Printf`/`_WPrintf`: argument registers, i.e. the output callback, its argument, the format, the `va_list` pointer, and the wide flag if present.
2. `_Putfld`/`_Getfld`: every `_Pft`/`_Sft` field offset read or written, and the struct size. These include the value union, the string pointer, the prefix/width/precision/zero/length fields, the flags, and the qualifier.
3. `_Ldtob`, `_Litob` and `_Genld`: which `_Pft` fields they consume, and the return contract.
4. `_Scanf` and `_Getint`/`_Getfloat`/`_Getstr`/`_Skip`: the `_Sft` layout and the input callback signature.

With those, the engine can be implemented as one coherent unit (formatting, scanning, floating-point conversion, wide variants), with `static_assert`ed layouts and tests against host `printf`/`scanf`.
