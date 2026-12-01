#include "prx/libc/include/general/VabiMacros.hpp"
#include "prx/libSceNKWebKit/include/HitTestLocationExports.hpp"
#include "prx/libSceNKWebKit/include/HitTestLocationLifetimeExports.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>

using NKWebKit::WebCoreAbi::LegacyHitTestLocation;

static void Check(bool value, int line) {
    if (!value) {
        std::fprintf(stderr, "hit test location lifetime check failed at line %d\n", line);
        std::fflush(stderr);
        std::_Exit(1);
    }
}
#define Require(value) Check((value), __LINE__)

static const auto defaultConstructors = {&_ZN7WebCore15HitTestLocationC1Ev, &_ZN7WebCore15HitTestLocationC2Ev};
static const auto copyConstructors = {&_ZN7WebCore15HitTestLocationC1ERKS0_, &_ZN7WebCore15HitTestLocationC2ERKS0_};

template <typename TFunction>
static bool Throws(TFunction function) {
    try {
        function();
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

int main() {
    for (const auto construct : defaultConstructors) {
        alignas(4) unsigned char bytes[68];
        std::memset(bytes, 0xA5, sizeof(bytes));
        construct(reinterpret_cast<LegacyHitTestLocation*>(bytes));
        for (int i = 0; i < 64; ++i) Require(bytes[i] == 0);
        Require(bytes[64] == 0 && bytes[65] == 1);
        Require(bytes[66] == 0xA5 && bytes[67] == 0xA5);
        Require(Throws([construct] { construct(nullptr); }));
    }
    const WebCore::FloatPoint points[] = {{0.0f, 0.0f}, {10.5f, -20.25f}, {-3.0f, 7.75f}};
    for (const auto copy : copyConstructors) {
        for (const auto& point : points) {
            LegacyHitTestLocation source{};
            _ZN7WebCore15HitTestLocationC1ERKNS_10FloatPointE(&source, &point);
            source.isRectBased = true;
            source.isRectilinear = false;
            alignas(4) unsigned char bytes[68];
            std::memset(bytes, 0x5A, sizeof(bytes));
            copy(reinterpret_cast<LegacyHitTestLocation*>(bytes), &source);
            Require(std::memcmp(bytes, &source, 66) == 0);
            Require(bytes[66] == 0x5A && bytes[67] == 0x5A);
        }
        LegacyHitTestLocation self{};
        alignas(4) unsigned char bytes[68];
        std::memset(bytes, 0x11, sizeof(bytes));
        LegacyHitTestLocation* location = reinterpret_cast<LegacyHitTestLocation*>(bytes);
        copy(location, location);
        for (int i = 0; i < 68; ++i) Require(bytes[i] == 0x11);
        Require(Throws([copy, &self] { copy(nullptr, &self); }));
        Require(Throws([copy, &self] { copy(&self, nullptr); }));
    }
    return 0;
}
