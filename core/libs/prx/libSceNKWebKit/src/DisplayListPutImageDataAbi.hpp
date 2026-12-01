#pragma once

#include "prx/libSceNKWebKit/src/DisplayListItemAbi.hpp"

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace NKWebKit::DisplayListPutImageDataAbi {

enum class AlphaPremultiplication : std::uint8_t {
    Premultiplied,
    Unpremultiplied,
};

struct ImageData {
    std::uint32_t refCount;
    WebCore::IntSize size;
    unsigned char padding[4];
    void* data;
};

struct PutImageData {
    DisplayListAbi::DrawingItem drawingItem;
    WebCore::IntRect srcRect;
    WebCore::IntPoint destPoint;
    ImageData* imageData;
    AlphaPremultiplication inputFormat;
    AlphaPremultiplication destFormat;
    unsigned char padding[6];
};

static_assert(sizeof(AlphaPremultiplication) == 1);

static_assert(std::is_standard_layout_v<ImageData>);
static_assert(sizeof(ImageData) == 24);
static_assert(alignof(ImageData) == 8);
static_assert(offsetof(ImageData, refCount) == 0);
static_assert(offsetof(ImageData, size) == 4);
static_assert(offsetof(ImageData, data) == 16);

static_assert(std::is_standard_layout_v<PutImageData>);
static_assert(sizeof(PutImageData) == 80);
static_assert(alignof(PutImageData) == 8);
static_assert(offsetof(PutImageData, drawingItem) == 0);
static_assert(offsetof(PutImageData, srcRect) == 40);
static_assert(offsetof(PutImageData, destPoint) == 56);
static_assert(offsetof(PutImageData, imageData) == 64);
static_assert(offsetof(PutImageData, inputFormat) == 72);
static_assert(offsetof(PutImageData, destFormat) == 73);

}
