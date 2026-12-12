# libkernel_sys

## remove `Bq2a8HmmUoY`

## remove `-cbfK7bCKQU`

## add Functional

- [__cfi_slowpath and __cfi_slowpath_diag](../../../core/libs/prx/libkernel_sys/CfiSlowPath.cpp) (libkernel_sys) follow LLVM 18.1.8's [compiler-rt `CfiSlowPathCommon`](https://github.com/llvm/llvm-project/blob/llvmorg-18.1.8/compiler-rt/lib/cfi/cfi.cpp#L345-L367), unmeasured on a console. How the console finds a module's `__cfi_check` is unknown; here it is the module's own export `__cfi_check`, `iSB5fJWVqIU` or either with `#guest`. A target outside every module (its `PT_LOAD` pages on Linux, its PE image on Windows, forwarders excluded), or below its `__cfi_check` page, throws `std::runtime_error` where compiler-rt traps; `__cfi_slowpath_diag` with data reports it through `__ubsan_handle_cfi_check_fail` and returns. A module without its own `__cfi_check`, host libraries included, is unchecked; otherwise `__cfi_check(id, target, diagData)` is called. macOS throws through `NotImplemented_nid_no_patch`: compiler-rt has no Mach-O runtime and no macOS build was available.
- [__cfi_slowpath on Windows](../../../core/libs/prx/libkernel_sys/CfiSlowPath.cpp) (libkernel_sys) counts DLL loads and unloads through an `LdrRegisterDllNotification` callback that is never unregistered, so `libkernel_sys` must not be unloaded at run time; the program links it at launch. Closes when: the callback is unregistered safely before an unload.
