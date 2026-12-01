#include "prx/libSceNKWebKit/libSceNKWebKit.hpp"
#include "prx/libc/include/general/VabiMacros.hpp"
#include "prx/libkernel/include/Api.hpp"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>

using NKWebKit::JscCachePayloadAbi::CachePayload;
using NKWebKit::JscCachePayloadAbi::MallocPtr;

static void Check(bool value, int line) {
    if (!value) {
        std::fprintf(stderr, "JSC::CachePayload check failed at line %d\n", line);
        std::abort();
    }
}

#define Require(value) Check((value), __LINE__)

template<typename TFunction>
static bool Throws(TFunction function) {
    try {
        function();
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

static CachePayload Filled() {
    CachePayload payload;
    std::memset(&payload, 0xA5, sizeof(payload));
    return payload;
}

static bool IsEmptyMalloc(const CachePayload& payload) {
    return payload.index == 1 && !payload.allocation.data.pointer && !payload.allocation.size;
}

static bool IsMapped(void* address, std::size_t bytes) {
    char residency[16]{};
    return mincore_nid_postfix(address, bytes, residency) == 0;
}

static void TestEmpty() {
    CachePayload payload = Filled();
    Require(_ZN3JSC12CachePayload16makeEmptyPayloadEv(&payload) == &payload);
    Require(IsEmptyMalloc(payload));
    _ZN3JSC12CachePayloadD1Ev(&payload);
    Require(payload.index == 0xFFFFFFFF);
}

static void TestMalloc() {
    auto* bytes = static_cast<std::uint8_t*>(_ZN3WTF10fastMallocEm(32));
    std::memset(bytes, 0x3C, 32);
    MallocPtr source{bytes};
    CachePayload payload = Filled();
    Require(_ZN3JSC12CachePayload17makeMallocPayloadEON3WTF9MallocPtrIhNS1_10FastMallocEEEm(&payload, &source, 32) == &payload);
    Require(!source.pointer);
    Require(payload.index == 1 && payload.allocation.data.pointer == bytes && payload.allocation.size == 32);

    CachePayload moved = Filled();
    _ZN3JSC12CachePayloadC1EOS0_(&moved, &payload);
    Require(moved.index == 1 && moved.allocation.data.pointer == bytes && moved.allocation.size == 32);
    Require(IsEmptyMalloc(payload));
    Require(bytes[31] == 0x3C);

    CachePayload again = Filled();
    _ZN3JSC12CachePayloadC2EOS0_(&again, &moved);
    Require(again.index == 1 && again.allocation.data.pointer == bytes && again.allocation.size == 32);
    Require(IsEmptyMalloc(moved));

    _ZN3JSC12CachePayloadD1Ev(&payload);
    _ZN3JSC12CachePayloadD1Ev(&moved);
    _ZN3JSC12CachePayloadD1Ev(&again);
    Require(again.index == 0xFFFFFFFF);

    MallocPtr empty{nullptr};
    CachePayload nullPayload = Filled();
    _ZN3JSC12CachePayload17makeMallocPayloadEON3WTF9MallocPtrIhNS1_10FastMallocEEEm(&nullPayload, &empty, 7);
    Require(nullPayload.index == 1 && !nullPayload.allocation.data.pointer && nullPayload.allocation.size == 7);
    _ZN3JSC12CachePayloadD1Ev(&nullPayload);
}

static void TestMapped() {
    constexpr std::size_t bytes = 0x4000;
    void* page = mmap_nid_postfix(nullptr, bytes, 3, 0x1002, -1, 0);
    Require(page != reinterpret_cast<void*>(-1));
    static_cast<unsigned char*>(page)[0] = 0x77;
    WTF::MappedFileData mapped{page, static_cast<unsigned>(bytes)};
    CachePayload payload = Filled();
    Require(_ZN3JSC12CachePayload17makeMappedPayloadEON3WTF14FileSystemImpl14MappedFileDataE(&payload, &mapped) == &payload);
    Require(!mapped.data && !mapped.size);
    Require(payload.index == 0 && payload.mapped.data == page && payload.mapped.size == bytes);

    CachePayload moved = Filled();
    _ZN3JSC12CachePayloadC1EOS0_(&moved, &payload);
    Require(moved.index == 0 && moved.mapped.data == page && moved.mapped.size == bytes);
    Require(IsEmptyMalloc(payload));
    Require(IsMapped(page, bytes));

    _ZN3JSC12CachePayloadD1Ev(&payload);
    Require(IsMapped(page, bytes) && static_cast<unsigned char*>(page)[0] == 0x77);
    _ZN3JSC12CachePayloadD1Ev(&moved);
    Require(!IsMapped(page, bytes));
    Require(moved.index == 0xFFFFFFFF);

    WTF::MappedFileData unmapped{};
    CachePayload emptyMapping = Filled();
    _ZN3JSC12CachePayload17makeMappedPayloadEON3WTF14FileSystemImpl14MappedFileDataE(&emptyMapping, &unmapped);
    Require(emptyMapping.index == 0 && !emptyMapping.mapped.data && !emptyMapping.mapped.size);
    _ZN3JSC12CachePayloadD1Ev(&emptyMapping);
}

static void TestValuelessAndInvalid() {
    CachePayload valueless = Filled();
    valueless.index = 0xFFFFFFFF;
    CachePayload moved = Filled();
    _ZN3JSC12CachePayloadC1EOS0_(&moved, &valueless);
    Require(moved.index == 0xFFFFFFFF);
    Require(IsEmptyMalloc(valueless));
    _ZN3JSC12CachePayloadD1Ev(&moved);
    Require(moved.index == 0xFFFFFFFF);
    _ZN3JSC12CachePayloadD1Ev(&valueless);

    CachePayload target = Filled();
    for (std::uint32_t index : {2u, 0xFFu, 0x100u, 0x101u, 0xFFFFFF00u, 0xFFFFFF01u, 0xFFFFFFFEu}) {
        CachePayload invalid = Filled();
        invalid.index = index;
        Require(Throws([&] { _ZN3JSC12CachePayloadC1EOS0_(&target, &invalid); }));
        Require(target.index == 0xA5A5A5A5 && invalid.index == index);
        Require(Throws([&] { _ZN3JSC12CachePayloadD1Ev(&invalid); }));
        Require(invalid.index == index);
    }
    Require(Throws([&] { _ZN3JSC12CachePayloadD1Ev(nullptr); }));
    Require(Throws([&] { _ZN3JSC12CachePayloadC1EOS0_(&target, nullptr); }));
    Require(Throws([&] { _ZN3JSC12CachePayloadC1EOS0_(nullptr, &target); }));
    Require(Throws([&] { _ZN3JSC12CachePayload16makeEmptyPayloadEv(nullptr); }));
    Require(Throws([&] { _ZN3JSC12CachePayload17makeMallocPayloadEON3WTF9MallocPtrIhNS1_10FastMallocEEEm(&target, nullptr, 0); }));
    Require(Throws([&] { _ZN3JSC12CachePayload17makeMappedPayloadEON3WTF14FileSystemImpl14MappedFileDataE(&target, nullptr); }));
}

int main() {
    TestEmpty();
    TestMalloc();
    TestMapped();
    TestValuelessAndInvalid();
    return 0;
}
