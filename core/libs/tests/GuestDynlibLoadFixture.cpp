#include "SceTypes.hpp"

#include <cstddef>
#include <cstdint>

namespace {

int starts = 0;

int APS5_VABI Start(std::size_t, const void*, void*) {
    ++starts;
    return 7;
}

}

extern "C" {

struct GuestLifecycle {
    std::uint64_t magic;
    std::uint64_t unused;
    int (APS5_VABI* entry)(std::size_t, const void*, void*);
    std::uint64_t unusedCount;
    std::uint64_t initializerCount;
    std::uint64_t unusedFinalizers;
    std::uint64_t state;
    std::uint64_t owner;
};

GuestLifecycle __aps5_guest_lifecycle_nid_no_patch = {0x415053354c494658ull, 0, Start, 0, 0, 0, 0, 0};

int GuestDynlibLoadStarts() {
    return starts;
}

}
