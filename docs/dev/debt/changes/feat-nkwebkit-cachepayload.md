# libSceNKWebKit

## add Functional

- [JSC::CachePayload](../../../core/libs/prx/libSceNKWebKit/src/JscCachePayload.cpp) (libSceNKWebKit) - not compared with a console module. The 24-byte layout in `JscCachePayloadExports.hpp` (`VMMalloc` is `FastMalloc` without `MALLOC_HEAP_BREAKDOWN`) follows [CachePayload.h](https://github.com/neonmodder123/PS5-WebKit-11.x/blob/80f77e94c63ee7202eec3d4b5b1a021dd89011ba/Source/JavaScriptCore/runtime/CachePayload.h#L48-L50) and assumes a libc++ ABI v1 4-byte index at 16; the low byte is read. The exports follow [CachePayload.cpp](https://github.com/neonmodder123/PS5-WebKit-11.x/blob/80f77e94c63ee7202eec3d4b5b1a021dd89011ba/Source/JavaScriptCore/runtime/CachePayload.cpp#L31-L57): the moved-from payload becomes an empty malloc payload, mappings are released through `MappedFileData::~MappedFileData` and buffers through `WTF::fastFree`. An index other than 0, 1 or `0xFF` and null pointers throw `std::invalid_argument`. Closes when: compared with a console module.

## remove | `_ZN3JSC12CachePayload16makeEmptyPayloadEv` | `kC-1WFDy3EU` |

## remove | `_ZN3JSC12CachePayload17makeMallocPayloadEON3WTF9MallocPtrIhNS1_10FastMallocEEEm` | `8O0T16ycgH8` |

## remove | `_ZN3JSC12CachePayload17makeMappedPayloadEON3WTF14FileSystemImpl14MappedFileDataE` | `7fqPcHU-PQU` |

## remove | `_ZN3JSC12CachePayloadC1EOS0_` | `pp+0lObTso0` |

## remove | `_ZN3JSC12CachePayloadC2EOS0_` | `pm1zY5K6mBA` |

## remove | `_ZN3JSC12CachePayloadD1Ev` | `GbLGdmiF5BI` |
