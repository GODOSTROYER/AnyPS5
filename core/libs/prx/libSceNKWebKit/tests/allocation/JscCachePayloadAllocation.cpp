#include "prx/libc/include/general/VabiMacros.hpp"
#include "prx/libSceNKWebKit/include/JscCachePayloadExports.hpp"
#include "prx/libSceNKWebKit/include/WtfExports.hpp"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <source_location>
#include <unordered_set>

namespace {

std::unordered_set<void*> liveAllocations;
std::size_t releasedMappings = 0;

void Check(bool condition, std::source_location location = std::source_location::current()) {
    if (!condition) {
        std::fprintf(stderr, "JSC::CachePayload allocation test failed at line %u\n", location.line());
        std::abort();
    }
}

}  // namespace

extern "C" {

void* APS5_VABI _ZN3WTF10fastMallocEm(std::size_t size) {
    void* allocation = std::malloc(size ? size : 1);
    Check(allocation != nullptr);
    liveAllocations.insert(allocation);
    return allocation;
}

void APS5_VABI _ZN3WTF8fastFreeEPv(void* ptr) {
    if (!ptr) return;
    Check(liveAllocations.erase(ptr) == 1);
    std::free(ptr);
}

void APS5_VABI _ZN3WTF14FileSystemImpl14MappedFileDataD1Ev(WTF::MappedFileData* self) {
    Check(self != nullptr);
    if (self->data) ++releasedMappings;
    self->data = nullptr;
    self->size = 0;
}

}

namespace {

using NKWebKit::JscCachePayloadAbi::CachePayload;
using NKWebKit::JscCachePayloadAbi::MallocPtr;

CachePayload Filled() {
    CachePayload payload;
    std::memset(&payload, 0xA5, sizeof(payload));
    return payload;
}

void TestMallocOwnerFrees() {
    auto* bytes = static_cast<std::uint8_t*>(_ZN3WTF10fastMallocEm(32));
    MallocPtr source{bytes};
    CachePayload payload = Filled();
    _ZN3JSC12CachePayload17makeMallocPayloadEON3WTF9MallocPtrIhNS1_10FastMallocEEEm(&payload, &source, 32);
    CachePayload moved = Filled();
    _ZN3JSC12CachePayloadC1EOS0_(&moved, &payload);
    CachePayload again = Filled();
    _ZN3JSC12CachePayloadC2EOS0_(&again, &moved);
    Check(liveAllocations.size() == 1 && liveAllocations.count(bytes) == 1);

    _ZN3JSC12CachePayloadD1Ev(&payload);
    _ZN3JSC12CachePayloadD1Ev(&moved);
    Check(liveAllocations.count(bytes) == 1);
    _ZN3JSC12CachePayloadD1Ev(&again);
    Check(liveAllocations.empty());
    Check(releasedMappings == 0);
}

void TestEmptyAndValuelessFreeNothing() {
    auto* unrelated = _ZN3WTF10fastMallocEm(8);
    CachePayload empty = Filled();
    _ZN3JSC12CachePayload16makeEmptyPayloadEv(&empty);
    CachePayload moved = Filled();
    _ZN3JSC12CachePayloadC1EOS0_(&moved, &empty);
    _ZN3JSC12CachePayloadD1Ev(&empty);
    _ZN3JSC12CachePayloadD1Ev(&moved);

    CachePayload valueless = Filled();
    valueless.index = 0xFFFFFFFF;
    _ZN3JSC12CachePayloadD1Ev(&valueless);
    Check(liveAllocations.size() == 1 && liveAllocations.count(unrelated) == 1);
    _ZN3WTF8fastFreeEPv(unrelated);
    Check(releasedMappings == 0);
}

void TestMappedReleasesOnce() {
    unsigned char storage[16]{};
    WTF::MappedFileData mapped{storage, sizeof(storage)};
    CachePayload payload = Filled();
    _ZN3JSC12CachePayload17makeMappedPayloadEON3WTF14FileSystemImpl14MappedFileDataE(&payload, &mapped);
    CachePayload moved = Filled();
    _ZN3JSC12CachePayloadC1EOS0_(&moved, &payload);
    _ZN3JSC12CachePayloadD1Ev(&payload);
    Check(releasedMappings == 0);
    _ZN3JSC12CachePayloadD1Ev(&moved);
    Check(releasedMappings == 1);
    Check(liveAllocations.empty());
    releasedMappings = 0;
}

}  // namespace

int main() {
    TestMallocOwnerFrees();
    TestEmptyAndValuelessFreeNothing();
    TestMappedReleasesOnce();
    std::puts("JSC::CachePayload allocation tests passed");
    return 0;
}
