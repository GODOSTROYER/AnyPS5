# libSceLibcInternal

## remove `xdHqQoggdfo` |

## remove `f1ZGLUnQGgo` |

## remove `1LvbNeZZJ-o` |

## remove `CDm+TUClE7E` |

## remove `TEtyeXjcZ0w` |

## remove `yIn4l8OO1zA` |

## remove `1eVdDzPtzD4` |

## remove `1TaQLyPDJEY` |

## change [_ZNSt10filesystem11_EquivalentEPKcS1_]

- [_ZNSt10filesystem11_EquivalentEPKcS1_](../../../core/libs/prx/libSceLibcInternal/FilesystemEquivalent.cpp) (libSceLibcInternal, NID `XD9FmX1mavU`) - no module was read and no console measured. The result follows Dinkumware's `_Equivalent` in [crt.vc12 `filesys.h`](https://github.com/ganboing/crt.vc12/blob/f1d47126bf13d1c9dccaa6c53b72217fd0474968/src/filesys.h#L432-L507): -1 when neither name resolves, 0 when one does not or they name different files, 1 for the same file. File identity is `stat`'s device and inode, following symbolic links as the Windows original's `CreateFile` does; the guest inode is 32 bits, so distinct host files whose inodes agree in their low 32 bits compare equal.

## add Functional

- [numpunct<char> and num_put<wchar_t>(size_t) constructors](../../../core/libs/prx/libSceLibcInternal/NumpunctConstruction.cpp) (libSceLibcInternal, NIDs `1LvbNeZZJ-o`, `CDm+TUClE7E`, `TEtyeXjcZ0w`, `yIn4l8OO1zA`, `1eVdDzPtzD4`, `xdHqQoggdfo`, `f1ZGLUnQGgo`) - the five `numpunct<char>` exports forward to libc's implementation of the same names, so they share its gaps; the two [`num_put<wchar_t>(size_t)`](../../../core/libs/prx/libSceLibcInternal/NumPutField.cpp) constructors set the vtable and reference count as its `_Locinfo` constructor does, Dinkumware's `_Init` being empty for `num_put`. Not compared with the console module.
- [std::locale::_Setgloballocale](../../../core/libs/prx/libSceLibcInternal/LocaleGlobal.cpp) (libSceLibcInternal, NID `1TaQLyPDJEY`) - stores the pointer as given, null included, as the global locale `std::locale::_Getgloballocale` returns, as Dinkumware's [crt.vc12 `locale0.cpp`](https://github.com/ganboing/crt.vc12/blob/f1d47126bf13d1c9dccaa6c53b72217fd0474968/src/locale0.cpp#L95-L109) does. The cleanup that version registers on first use, which deletes the global locale at exit, is not reproduced. Not compared with the console module.
