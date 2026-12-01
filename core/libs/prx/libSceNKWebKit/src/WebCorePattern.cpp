// Derived from https://github.com/WebKit/WebKit/blob/c55364d53f971f63a709976f168d932d558b8909/Source/WebCore/platform/graphics/Pattern.cpp
/*
 * Copyright (C) 2006, 2007, 2008 Apple Inc.  All rights reserved.
 * Copyright (C) 2008 Eric Seidel <eric@webkit.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE. 
 */

// Derived from https://github.com/neonmodder123/PS5-WebKit-11.x/blob/80f77e94c63ee7202eec3d4b5b1a021dd89011ba/Source/WebCore/platform/graphics/Pattern.cpp
/*
 * Copyright (C) 2006-2021 Apple Inc.  All rights reserved.
 * Copyright (C) 2008 Eric Seidel <eric@webkit.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE. 
 */

#include "prx/libSceNKWebKit/include/WebCorePatternExports.hpp"
#include "prx/libSceNKWebKit/include/WtfExports.hpp"
#include "prx/libSceNKWebKit/include/WtfParkingLotExports.hpp"
#include "prx/libSceNKWebKit/src/PasteboardImageAbi.hpp"
#include "prx/libSceNKWebKit/src/WebCorePatternAbi.hpp"
#include "prx/libSceNKWebKit/src/WebCoreTypes.hpp"
#include "prx/libSceNKWebKit/src/WtfParkingLotAbi.hpp"

#include <atomic>
#include <cstdint>
#include <new>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

using NKWebKit::WebCoreAbi::ImageBufferDeletingDestructorSlot;
using NKWebKit::WebCoreAbi::ImageBufferHeader;
using NKWebKit::WebCoreAbi::kSourceImageIdentifierIndex;
using NKWebKit::WebCoreAbi::kSourceImageImageBufferIndex;
using NKWebKit::WebCoreAbi::kSourceImageNativeImageIndex;
using NKWebKit::WebCoreAbi::kSourceImageValuelessIndex;
using NKWebKit::WebCoreAbi::LegacyImage;
using NKWebKit::WebCoreAbi::LegacyPattern;
using NKWebKit::WebCoreAbi::LegacyPatternRef;
using NKWebKit::WebCoreAbi::Pattern;
using NKWebKit::WebCoreAbi::RenderingResourceDeletingDestructorSlot;
using NKWebKit::WebCoreAbi::RenderingResourceHeader;
using NKWebKit::WebCoreAbi::SourceImage;
using NKWebKit::WebCoreAbi::SourceImageVariant;
using NKWebKit::WebCoreAbi::ThreadSafeWeakPtrControlBlock;
using NKWebKit::WtfAbi::Lock;

template<typename T>
T& Checked(T* pointer, const char* operation, const char* what) {
    if (!pointer) throw std::invalid_argument(std::string("WebCore::Pattern::") + operation + ": null " + what);
    return *pointer;
}

void CallDeletingDestructor(void* object, const void* const* vtable, unsigned slot, const char* what) {
    if (!vtable || !vtable[slot]) throw std::invalid_argument(std::string("WebCore::Pattern::~Pattern: ") + what + " has no deleting destructor");
    using DeletingDestructor = void (APS5_VABI*)(void* self);
    reinterpret_cast<DeletingDestructor>(const_cast<void*>(vtable[slot]))(object);
}

void LockControlBlock(Lock& lock) {
    std::uint8_t expected = 0;
    if (!std::atomic_ref<std::uint8_t>(lock.byte).compare_exchange_weak(expected, 1, std::memory_order_acquire))
        _ZN3WTF4Lock8lockSlowEv(&lock);
}

void UnlockControlBlock(Lock& lock) {
    std::uint8_t expected = 1;
    if (!std::atomic_ref<std::uint8_t>(lock.byte).compare_exchange_weak(expected, 0, std::memory_order_release))
        _ZN3WTF4Lock10unlockSlowEv(&lock);
}

void DerefNativeImage(RenderingResourceHeader* image) {
    if (!image) return;
    ThreadSafeWeakPtrControlBlock& controlBlock = *image->controlBlock;
    void* object = nullptr;
    bool shouldDeleteControlBlock = false;
    LockControlBlock(controlBlock.lock);
    if (--controlBlock.strongReferenceCount) {
        UnlockControlBlock(controlBlock.lock);
        return;
    }
    object = std::exchange(controlBlock.object, nullptr);
    if (!controlBlock.weakReferenceCount) shouldDeleteControlBlock = true;
    UnlockControlBlock(controlBlock.lock);
    if (object) {
        auto* resource = static_cast<RenderingResourceHeader*>(object);
        CallDeletingDestructor(resource, resource->vtable, RenderingResourceDeletingDestructorSlot, "WebCore::RenderingResource");
    }
    if (shouldDeleteControlBlock) _ZN3WTF8fastFreeEPv(&controlBlock);
}

void DerefImageBuffer(ImageBufferHeader* buffer) {
    if (!buffer) return;
    std::atomic_ref<std::uint32_t> refCount(buffer->refCount);
    if (refCount.fetch_sub(1) - 1) return;
    refCount.store(1);
    CallDeletingDestructor(buffer, buffer->vtable, ImageBufferDeletingDestructorSlot, "WebCore::ImageBuffer");
}

void ValidateVariant(const SourceImageVariant& variant) {
    switch (variant.index) {
    case kSourceImageNativeImageIndex:
    case kSourceImageImageBufferIndex: {
        if (!variant.storage) return;
        const auto* header = reinterpret_cast<const RenderingResourceHeader*>(static_cast<std::uintptr_t>(variant.storage));
        if (variant.index == kSourceImageNativeImageIndex && !header->controlBlock)
            throw std::invalid_argument("WebCore::Pattern::~Pattern: WebCore::NativeImage without a ThreadSafeWeakPtrControlBlock");
        return;
    }
    case kSourceImageIdentifierIndex:
    case kSourceImageValuelessIndex:
        return;
    default:
        throw std::invalid_argument("WebCore::Pattern::~Pattern: invalid SourceImage variant index");
    }
}

void DestroyVariant(SourceImageVariant& variant) {
    const auto address = static_cast<std::uintptr_t>(variant.storage);
    switch (variant.index) {
    case kSourceImageNativeImageIndex:
        DerefNativeImage(reinterpret_cast<RenderingResourceHeader*>(address));
        return;
    case kSourceImageImageBufferIndex:
        DerefImageBuffer(reinterpret_cast<ImageBufferHeader*>(address));
        return;
    default:
        return;
    }
}

void DestroyPattern(Pattern& pattern) {
    SourceImage& tileImage = pattern.tileImage;
    const std::uint8_t engaged = tileImage.transformedImageVariant.engaged;
    if (engaged > 1) throw std::invalid_argument("WebCore::Pattern::~Pattern: invalid std::optional engaged flag");
    if (engaged) ValidateVariant(tileImage.transformedImageVariant.value);
    ValidateVariant(tileImage.imageVariant);
    if (engaged) DestroyVariant(tileImage.transformedImageVariant.value);
    DestroyVariant(tileImage.imageVariant);
}

}

extern "C" {

LegacyPatternRef APS5_VABI _ZN7WebCore7Pattern6createEON3WTF3RefINS_5ImageENS1_13DumbPtrTraitsIS3_EEEEbb(LegacyImage** tileImage, bool repeatX, bool repeatY) {
    LegacyImage*& image = Checked(tileImage, "create", "WTF::Ref<WebCore::Image>");
    auto* pattern = static_cast<LegacyPattern*>(_ZN3WTF10fastMallocEm(sizeof(LegacyPattern)));
    new (pattern) LegacyPattern{};
    pattern->refCount = 1;
    pattern->tileImage = std::exchange(image, nullptr);
    pattern->patternSpaceTransformation = WebCore::AffineTransform{};
    pattern->repeatX = repeatX;
    pattern->repeatY = repeatY;
    return LegacyPatternRef(pattern);
}

void APS5_VABI _ZN7WebCore7Pattern24setPatternSpaceTransformERKNS_15AffineTransformE(LegacyPattern* self, const WebCore::AffineTransform* patternSpaceTransformation) {
    LegacyPattern& pattern = Checked(self, "setPatternSpaceTransform", "this");
    pattern.patternSpaceTransformation = Checked(patternSpaceTransformation, "setPatternSpaceTransform", "AffineTransform");
}

void APS5_VABI _ZN7WebCore7PatternD1Ev(Pattern* self) {
    DestroyPattern(Checked(self, "~Pattern", "this"));
}

void APS5_VABI _ZN7WebCore7PatternD2Ev(Pattern* self) {
    DestroyPattern(Checked(self, "~Pattern", "this"));
}

}
