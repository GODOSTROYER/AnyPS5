#pragma once

#include "SceTypes.hpp"
#include "prx/libSceNKWebKit/include/WtfExports.hpp"
#include "prx/libSceNKWebKit/src/WebCoreGradientAbi.hpp"
#include "prx/libSceNKWebKit/src/WebCoreTypes.hpp"

#include <cstdint>
#include <utility>

namespace NKWebKit::WebCoreAbi {

struct LegacyGradientRef {
    LegacyGradient* ptr;

    explicit LegacyGradientRef(LegacyGradient* adopted) : ptr(adopted) {}
    LegacyGradientRef(const LegacyGradientRef&) = delete;
    LegacyGradientRef(LegacyGradientRef&& other) noexcept : ptr(std::exchange(other.ptr, nullptr)) {}
    LegacyGradientRef& operator=(const LegacyGradientRef&) = delete;
    LegacyGradientRef& operator=(LegacyGradientRef&&) = delete;
    ~LegacyGradientRef();
};

}

extern "C" {

NKWebKit::WebCoreAbi::LegacyGradientRef APS5_VABI _ZN7WebCore8Gradient6createEON3WTF7VariantIJNS0_10LinearDataENS0_10RadialDataENS0_9ConicDataEEEE(NKWebKit::WebCoreAbi::LegacyGradientData* data);
void APS5_VABI _ZN7WebCore8Gradient12addColorStopEONS0_9ColorStopE(NKWebKit::WebCoreAbi::LegacyGradient* self, NKWebKit::WebCoreAbi::LegacyGradientColorStop* stop);
void APS5_VABI _ZN7WebCore8Gradient19setSortedColorStopsEON3WTF6VectorINS0_9ColorStopELm2ENS1_15CrashOnOverflowELm16ENS1_10FastMallocEEE(NKWebKit::WebCoreAbi::LegacyGradient* self, NKWebKit::WebCoreAbi::LegacyGradientColorStopVector* stops);
void APS5_VABI _ZN7WebCore8Gradient15setSpreadMethodENS_20GradientSpreadMethodE(NKWebKit::WebCoreAbi::LegacyGradient* self, std::uint8_t spreadMethod);
void APS5_VABI _ZN7WebCore8Gradient25setGradientSpaceTransformERKNS_15AffineTransformE(NKWebKit::WebCoreAbi::LegacyGradient* self, const WebCore::AffineTransform* gradientSpaceTransformation);
void APS5_VABI _ZN7WebCore8GradientD1Ev(NKWebKit::WebCoreAbi::LegacyGradient* self);
void APS5_VABI _ZN7WebCore8GradientD2Ev(NKWebKit::WebCoreAbi::LegacyGradient* self);

}

namespace NKWebKit::WebCoreAbi {

inline void DerefLegacyGradient(LegacyGradient* gradient) {
    const unsigned remaining = gradient->refCount - 1;
    if (remaining) {
        gradient->refCount = remaining;
        return;
    }
    _ZN7WebCore8GradientD1Ev(gradient);
    _ZN3WTF8fastFreeEPv(gradient);
}

inline LegacyGradientRef::~LegacyGradientRef() {
    if (auto* gradient = std::exchange(ptr, nullptr)) DerefLegacyGradient(gradient);
}

}
