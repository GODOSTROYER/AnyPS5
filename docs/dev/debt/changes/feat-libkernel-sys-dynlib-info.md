# libkernel_sys

## remove | `__sys_dl_get_info` | `YbAunrti+54` |

## remove | `__sys_dl_get_list` | `XujojypwYYc` |

## remove | `__sys_dl_get_metadata` | `7OpNDDNMJyo` |

## remove | `__sys_dynlib_get_info2` | `nTc+tFajGqQ` |

## remove | `__sys_dynlib_get_info_for_libdbg` | `K7xiuldOPKw` |

## remove | `__sys_dynlib_get_list2` | `P0jjY6bxakI` |

## remove | `__sys_dynlib_get_list_for_libdbg` | `vpo3SbGFuEk` |

## add Functional

- [__sys_dynlib_get_list2 and __sys_dynlib_get_info2](../../../core/libs/prx/libkernel_sys/DynlibInfo.cpp) (libkernel_sys) are the syscalls behind `sceKernelGetModuleList2` and `sceKernelGetModuleInfo2` and return what those return, as `-1` with `errno`. Prototypes and checks follow fpPS4's [`sys_dynlib_get_info2`](https://github.com/red-prig/fpPS4/blob/8157760fd67a5ad02a53925701325fff2ded2c05/sys/kern/kern_dynlib.pas#L382-L409) and [`copyout_module_handle_list`](https://github.com/red-prig/fpPS4/blob/8157760fd67a5ad02a53925701325fff2ded2c05/sys/kern/kern_dynlib.pas#L541-L611), with the 0x160-byte record of its [`SceKernelModuleInfo`](https://github.com/red-prig/fpPS4/blob/8157760fd67a5ad02a53925701325fff2ded2c05/sys/kern/kern_dynlib.pas#L33-L40), source-derived and not console-measured. On a short array fpPS4 copies nothing; here the first `count` handles are written, as for `sceKernelGetModuleList`, so the limits of the `libkernel` entries apply
- [dynlib_get_obj_member](../../../core/libs/prx/libkernel_sys/DynlibInfo.cpp) (libkernel_sys, syscall 649) follows fpPS4's [`sys_dynlib_get_obj_member`](https://github.com/red-prig/fpPS4/blob/8157760fd67a5ad02a53925701325fff2ded2c05/sys/kern/kern_dynlib.pas#L618-L677), not console-measured: an unknown handle gives `ESRCH`, then the low byte of the member selects 1 init, 2 fini, 3 `eh_frame_hdr`, 4 `eh_frame`, 7 TLS image or 8 module parameters, any other `EINVAL`, and the address is written as a pointer (`EFAULT` if unwritable). Values are the `sceKernelGetModuleInfoInternal` fields of the module. The PS5 payload SDK [reads member 8](https://github.com/ps5-payload-dev/sdk/blob/6dfb63e80473652badecb1bbe56897a884fd0733/crt/kernel.c#L255-L272) through [syscall 649](https://github.com/ps5-payload-dev/sdk/blob/6dfb63e80473652badecb1bbe56897a884fd0733/crt/syscall.h#L44)
- [__sys_dl_get_info, __sys_dl_get_list, __sys_dl_get_metadata, __sys_dynlib_get_info_for_libdbg and __sys_dynlib_get_list_for_libdbg](../../../core/libs/prx/libkernel_sys/DynlibInfo.cpp) (libkernel_sys) return `-1` with `EPERM` without reading their arguments, as fpPS4's [`sys_dl_get_*`](https://github.com/red-prig/fpPS4/blob/8157760fd67a5ad02a53925701325fff2ded2c05/sys/kern/kern_dynlib.pas#L694-L709) do for a process that is not a debugger, core-dump or SysCore process (a title is none) and its [`*_for_libdbg`](https://github.com/red-prig/fpPS4/blob/8157760fd67a5ad02a53925701325fff2ded2c05/sys/kern/kern_dynlib.pas#L536-L539) outside development mode; prototypes are fpPS4's. In development mode the libdbg calls throw. Not console-measured

## add Unknown function info

- [dynlib_get_obj_member](../../../core/libs/prx/libkernel_sys/DynlibInfo.cpp) (libkernel_sys) throws for member 8 (module parameters), as `PT_SCE_MODULE_PARAM` of a module is not modelled, and on Windows and macOS for members 1, 2 and 7, whose `ModuleInfoEx` fields are not filled there. fpPS4 also leaves init and fini 0 for a module loaded with its `not_get_proc` flag; that flag is not modelled
- [get_module_info_list](../../../core/libs/prx/libkernel_sys/Export.Discovery.cpp) (libkernel_sys) keeps throwing, and `__sys_dl_get_info_2` stays in the table of additional exports: neither fpPS4's `kern_dynlib.pas` nor the PS5 payload SDK, which only has their stubs ([`__sys_dl_get_info_2`](https://github.com/john-tornblom/ps5-payload-sdk/blob/4bdc3fb919483a74199f09661692d9fb746e6b6b/sce_stubs/libkernel_sys.c#L58-L60), [`get_module_info_list`](https://github.com/john-tornblom/ps5-payload-sdk/blob/4bdc3fb919483a74199f09661692d9fb746e6b6b/sce_stubs/libkernel_sys.c#L626-L628)), gives a prototype, layout or behaviour
