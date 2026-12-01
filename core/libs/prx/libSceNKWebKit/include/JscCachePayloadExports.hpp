#pragma once

#include "SceTypes.hpp"
#include "prx/libc/include/general/VabiMacros.hpp"
#include "prx/libSceNKWebKit/src/WtfMemoryTypes.hpp"

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace NKWebKit::JscCachePayloadAbi {

struct MallocPtr {
    std::uint8_t* pointer;
};

struct MallocPayload {
    MallocPtr data;
    std::size_t size;
};

struct CachePayload {
    union {
        WTF::MappedFileData mapped;
        MallocPayload allocation;
    };
    std::uint32_t index;
};

static_assert(sizeof(MallocPtr) == 8);
static_assert(sizeof(MallocPayload) == 16);
static_assert(offsetof(MallocPayload, size) == 8);
static_assert(sizeof(CachePayload) == 24);
static_assert(alignof(CachePayload) == 8);
static_assert(offsetof(CachePayload, mapped) == 0);
static_assert(offsetof(CachePayload, allocation) == 0);
static_assert(offsetof(CachePayload, index) == 16);
static_assert(std::is_trivially_copyable_v<CachePayload>);

}

extern "C" {

NKWebKit::JscCachePayloadAbi::CachePayload* APS5_VABI _ZN3JSC12CachePayload16makeEmptyPayloadEv(NKWebKit::JscCachePayloadAbi::CachePayload* result);
NKWebKit::JscCachePayloadAbi::CachePayload* APS5_VABI _ZN3JSC12CachePayload17makeMallocPayloadEON3WTF9MallocPtrIhNS1_10FastMallocEEEm(NKWebKit::JscCachePayloadAbi::CachePayload* result, NKWebKit::JscCachePayloadAbi::MallocPtr* data, std::size_t size);
NKWebKit::JscCachePayloadAbi::CachePayload* APS5_VABI _ZN3JSC12CachePayload17makeMappedPayloadEON3WTF14FileSystemImpl14MappedFileDataE(NKWebKit::JscCachePayloadAbi::CachePayload* result, WTF::MappedFileData* data);
void APS5_VABI _ZN3JSC12CachePayloadC1EOS0_(NKWebKit::JscCachePayloadAbi::CachePayload* self, NKWebKit::JscCachePayloadAbi::CachePayload* other);
void APS5_VABI _ZN3JSC12CachePayloadC2EOS0_(NKWebKit::JscCachePayloadAbi::CachePayload* self, NKWebKit::JscCachePayloadAbi::CachePayload* other);
void APS5_VABI _ZN3JSC12CachePayloadD1Ev(NKWebKit::JscCachePayloadAbi::CachePayload* self);

}
