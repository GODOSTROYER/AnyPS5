#pragma once

#include "prx/libSceNKWebKit/src/WebCoreTypes.hpp"
#include "prx/libSceNKWebKit/src/WtfStringAbi.hpp"

#include <cstddef>
#include <type_traits>

namespace NKWebKit::WebCoreAbi {

struct LegacyImage {
    const void* const* vtable;
    unsigned refCount;
};

struct LegacySharedBuffer {
    unsigned refCount;
};

template <typename T>
struct LegacyVector {
    T* buffer;
    unsigned capacity;
    unsigned size;
};

struct LegacyPasteboardURL {
    WtfAbi::URL url;
    WtfAbi::StringImpl* title;
};

struct LegacyPasteboardImage {
    LegacyImage* image;
    LegacyPasteboardURL url;
    LegacySharedBuffer* resourceData;
    WtfAbi::StringImpl* resourceMIMEType;
    LegacyVector<WtfAbi::StringImpl*> clientTypes;
    LegacyVector<LegacySharedBuffer*> clientData;
    WtfAbi::StringImpl* suggestedName;
    WebCore::FloatSize imageSize;
};

inline constexpr unsigned LegacyImageDeletingDestructorSlot = 1;

static_assert(sizeof(LegacyImage) == 16);
static_assert(offsetof(LegacyImage, vtable) == 0);
static_assert(offsetof(LegacyImage, refCount) == 8);
static_assert(sizeof(LegacySharedBuffer) == 4);
static_assert(offsetof(LegacySharedBuffer, refCount) == 0);
static_assert(sizeof(LegacyVector<WtfAbi::StringImpl*>) == 16);
static_assert(offsetof(LegacyVector<WtfAbi::StringImpl*>, buffer) == 0);
static_assert(offsetof(LegacyVector<WtfAbi::StringImpl*>, capacity) == 8);
static_assert(offsetof(LegacyVector<WtfAbi::StringImpl*>, size) == 12);
static_assert(sizeof(LegacyVector<LegacySharedBuffer*>) == 16);
static_assert(sizeof(LegacyPasteboardURL) == 48);
static_assert(offsetof(LegacyPasteboardURL, url) == 0);
static_assert(offsetof(LegacyPasteboardURL, title) == 40);
static_assert(sizeof(LegacyPasteboardImage) == 120);
static_assert(alignof(LegacyPasteboardImage) == 8);
static_assert(offsetof(LegacyPasteboardImage, image) == 0);
static_assert(offsetof(LegacyPasteboardImage, url) == 8);
static_assert(offsetof(LegacyPasteboardImage, resourceData) == 56);
static_assert(offsetof(LegacyPasteboardImage, resourceMIMEType) == 64);
static_assert(offsetof(LegacyPasteboardImage, clientTypes) == 72);
static_assert(offsetof(LegacyPasteboardImage, clientData) == 88);
static_assert(offsetof(LegacyPasteboardImage, suggestedName) == 104);
static_assert(offsetof(LegacyPasteboardImage, imageSize) == 112);
static_assert(std::is_standard_layout_v<LegacyPasteboardImage>);
static_assert(std::is_trivially_copyable_v<LegacyPasteboardImage>);

}  // namespace NKWebKit::WebCoreAbi
