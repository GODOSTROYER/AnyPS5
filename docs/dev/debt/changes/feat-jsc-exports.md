# libSceJsc

## add Functional

- [Deprecated::ScriptCallArgumentHandler operator new and operator new[]](../../../core/libs/prx/libSceJsc/src/ScriptCallArgumentHandler.cpp) (libSceJsc) - not compared with a console module; whether the console build enables `ASSERT_NOT_REACHED` is unverified. Both ignore the size and return `0xbadbeef` without allocating, as the private inline operators of pinned [ScriptFunctionCall.h](https://github.com/WebKit/WebKit/blob/c55364d53f97/Source/JavaScriptCore/bindings/ScriptFunctionCall.h#L64-L68) do in a release build, because `MarkedArgumentBuffer` must not be heap allocated. A build with assertions would crash instead. Closes when: compared with a console module.

## remove | `_ZN10Deprecated25ScriptCallArgumentHandlernaEm` | `gsnLR9VxDdc` |

## remove | `_ZN10Deprecated25ScriptCallArgumentHandlernwEm` | `HJshvcn63K4` |
