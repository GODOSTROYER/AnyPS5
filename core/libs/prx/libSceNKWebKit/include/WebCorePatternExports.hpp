#pragma once

#include "SceTypes.hpp"
#include "prx/libSceNKWebKit/include/WtfExports.hpp"
#include "prx/libSceNKWebKit/src/PasteboardImageAbi.hpp"
#include "prx/libSceNKWebKit/src/WebCorePatternAbi.hpp"
#include "prx/libSceNKWebKit/src/WebCoreTypes.hpp"

#include <utility>

namespace NKWebKit::WebCoreAbi {

struct LegacyPatternRef {
    LegacyPattern* ptr;

    explicit LegacyPatternRef(LegacyPattern* adopted) : ptr(adopted) {}
    LegacyPatternRef(const LegacyPatternRef&) = delete;
    LegacyPatternRef(LegacyPatternRef&& other) noexcept : ptr(std::exchange(other.ptr, nullptr)) {}
    LegacyPatternRef& operator=(const LegacyPatternRef&) = delete;
    LegacyPatternRef& operator=(LegacyPatternRef&&) = delete;
    ~LegacyPatternRef();
};

inline void DerefLegacyImage(LegacyImage* image) {
    const unsigned remaining = image->refCount - 1;
    if (remaining) {
        image->refCount = remaining;
        return;
    }
    using DeletingDestructor = void (APS5_VABI*)(LegacyImage* self);
    reinterpret_cast<DeletingDestructor>(const_cast<void*>(image->vtable[LegacyImageDeletingDestructorSlot]))(image);
}

inline void DerefLegacyPattern(LegacyPattern* pattern) {
    const unsigned remaining = pattern->refCount - 1;
    if (remaining) {
        pattern->refCount = remaining;
        return;
    }
    if (pattern->tileImage) DerefLegacyImage(pattern->tileImage);
    _ZN3WTF8fastFreeEPv(pattern);
}

inline LegacyPatternRef::~LegacyPatternRef() {
    if (auto* pattern = std::exchange(ptr, nullptr)) DerefLegacyPattern(pattern);
}

}

extern "C" {

NKWebKit::WebCoreAbi::LegacyPatternRef APS5_VABI _ZN7WebCore7Pattern6createEON3WTF3RefINS_5ImageENS1_13DumbPtrTraitsIS3_EEEEbb(NKWebKit::WebCoreAbi::LegacyImage** tileImage, bool repeatX, bool repeatY);
void APS5_VABI _ZN7WebCore7Pattern24setPatternSpaceTransformERKNS_15AffineTransformE(NKWebKit::WebCoreAbi::LegacyPattern* self, const WebCore::AffineTransform* patternSpaceTransformation);
void APS5_VABI _ZN7WebCore7PatternD1Ev(NKWebKit::WebCoreAbi::Pattern* self);
void APS5_VABI _ZN7WebCore7PatternD2Ev(NKWebKit::WebCoreAbi::Pattern* self);

}
