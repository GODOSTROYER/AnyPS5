# libSceJsc

## add Functional

- [Deprecated::ScriptCallArgumentHandler operator new and operator new[]](../../../core/libs/prx/libSceJsc/src/ScriptCallArgumentHandler.cpp) (libSceJsc) - not compared with a console module; whether the console build enables `ASSERT_NOT_REACHED` is unverified. Both ignore the size and return `0xbadbeef` without allocating, as the private inline operators of [ScriptFunctionCall.h](https://github.com/neonmodder123/PS5-WebKit-11.x/blob/80f77e94c63ee7202eec3d4b5b1a021dd89011ba/Source/JavaScriptCore/inspector/ScriptFunctionCall.h#L69-L73) of the PS5 WebKit 11.x tree do in a release build, because `MarkedArgumentBuffer` must not be heap allocated. A build with assertions would crash instead. Closes when: compared with a console module.

## remove | `_ZN10Deprecated25ScriptCallArgumentHandlernaEm` | `gsnLR9VxDdc` |

## remove | `_ZN10Deprecated25ScriptCallArgumentHandlernwEm` | `HJshvcn63K4` |
