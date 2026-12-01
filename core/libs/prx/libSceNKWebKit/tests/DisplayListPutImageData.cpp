#include "prx/libSceNKWebKit/include/DisplayListPutImageDataExports.hpp"
#include "prx/libSceNKWebKit/include/WtfExports.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <source_location>
#include <stdexcept>
#include <string>

namespace {

using NKWebKit::DisplayListAbi::DrawingItemVtable;
using NKWebKit::DisplayListAbi::ItemType;
using NKWebKit::DisplayListPutImageDataAbi::AlphaPremultiplication;
using NKWebKit::DisplayListPutImageDataAbi::ImageData;
using NKWebKit::DisplayListPutImageDataAbi::PutImageData;

void Require(const bool condition, const std::source_location location = std::source_location::current()) {
    if (!condition) {
        std::fprintf(stderr, "DisplayList::PutImageData check failed at line %u\n", location.line());
        std::abort();
    }
}

const WebCore::IntRect g_srcRect{{3, 4}, {30, 20}};
const WebCore::IntPoint g_destPoint{-5, 7};

void Construct(PutImageData* item, ImageData** imageData) {
    _ZN7WebCore11DisplayList12PutImageDataC1ENS_22AlphaPremultiplicationEON3WTF3RefINS_9ImageDataENS3_13DumbPtrTraitsIS5_EEEERKNS_7IntRectERKNS_8IntPointES2_(
        item, AlphaPremultiplication::Unpremultiplied, imageData, &g_srcRect, &g_destPoint, AlphaPremultiplication::Premultiplied);
}

template<typename T> bool ThrowsNotImplemented(const char* name, T action) {
    try {
        action();
    } catch (const std::runtime_error& error) {
        return std::string(error.what()) == std::string(name) + " not implemented";
    }
    return false;
}

template<typename T> bool ThrowsInvalidArgument(T action) {
    try {
        action();
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

void TestItem() {
    ImageData imageData{3, {30, 20}, {}, nullptr};
    ImageData* reference = &imageData;
    alignas(8) unsigned char storage[sizeof(PutImageData)];
    auto* item = reinterpret_cast<PutImageData*>(storage);
    Construct(item, &reference);
    Require(!reference);
    Require(item->drawingItem.item.type == static_cast<std::uint8_t>(ItemType::PutImageData));
    Require(item->drawingItem.item.type == 39);
    Require(item->drawingItem.item.refCount == 1);
    Require(!item->drawingItem.extent.engaged);
    Require(item->imageData == &imageData);
    Require(imageData.refCount == 3);
    Require(item->srcRect.m_location.m_x == 3 && item->srcRect.m_location.m_y == 4);
    Require(item->srcRect.m_size.m_width == 30 && item->srcRect.m_size.m_height == 20);
    Require(item->destPoint.m_x == -5 && item->destPoint.m_y == 7);
    Require(item->inputFormat == AlphaPremultiplication::Unpremultiplied);
    Require(item->destFormat == AlphaPremultiplication::Premultiplied);

    const auto* table = static_cast<const DrawingItemVtable*>(item->drawingItem.item.vptr);
    Require(table->item.isDrawingItem(item));
    table->item.apply(item, nullptr);
    Require(!table->localBounds(item, nullptr).engaged);
    const auto bounds = table->globalBounds(item);
    Require(bounds.engaged);
    Require(bounds.value.x() == -5.0f && bounds.value.y() == 7.0f);
    Require(bounds.value.width() == 30.0f && bounds.value.height() == 20.0f);
    _ZN7WebCore11DisplayList12PutImageDataD1Ev(item);
    Require(imageData.refCount == 2);

    reference = &imageData;
    auto* allocated = static_cast<PutImageData*>(_ZN3WTF10fastMallocEm(sizeof(PutImageData)));
    Construct(allocated, &reference);
    _ZN7WebCore11DisplayList12PutImageDataD0Ev(allocated);
    Require(imageData.refCount == 1);

    reference = &imageData;
    Construct(item, &reference);
    Require(ThrowsNotImplemented("_ZN7WebCore11DisplayList12PutImageDataD2Ev", [&] { _ZN7WebCore11DisplayList12PutImageDataD2Ev(item); }));
    Require(imageData.refCount == 1);
    Require(item->imageData == &imageData);
}

void TestCopyConstructor() {
    ImageData imageData{1, {1, 1}, {}, nullptr};
    alignas(8) unsigned char storage[sizeof(PutImageData)];
    auto* item = reinterpret_cast<PutImageData*>(storage);
    Require(ThrowsNotImplemented("_ZN7WebCore11DisplayList12PutImageDataC1ENS_22AlphaPremultiplicationERKNS_9ImageDataERKNS_7IntRectERKNS_8IntPointES2_", [&] {
        _ZN7WebCore11DisplayList12PutImageDataC1ENS_22AlphaPremultiplicationERKNS_9ImageDataERKNS_7IntRectERKNS_8IntPointES2_(
            item, AlphaPremultiplication::Premultiplied, &imageData, &g_srcRect, &g_destPoint, AlphaPremultiplication::Premultiplied);
    }));
    Require(ThrowsNotImplemented("_ZN7WebCore11DisplayList12PutImageDataC2ENS_22AlphaPremultiplicationERKNS_9ImageDataERKNS_7IntRectERKNS_8IntPointES2_", [&] {
        _ZN7WebCore11DisplayList12PutImageDataC2ENS_22AlphaPremultiplicationERKNS_9ImageDataERKNS_7IntRectERKNS_8IntPointES2_(
            item, AlphaPremultiplication::Premultiplied, &imageData, &g_srcRect, &g_destPoint, AlphaPremultiplication::Premultiplied);
    }));
    Require(imageData.refCount == 1);
}

void TestNull() {
    ImageData imageData{2, {1, 1}, {}, nullptr};
    ImageData* reference = &imageData;
    ImageData* empty = nullptr;
    alignas(8) unsigned char storage[sizeof(PutImageData)];
    auto* item = reinterpret_cast<PutImageData*>(storage);
    Require(ThrowsInvalidArgument([&] { Construct(nullptr, &reference); }));
    Require(ThrowsInvalidArgument([&] { Construct(item, nullptr); }));
    Require(ThrowsInvalidArgument([&] { Construct(item, &empty); }));
    Require(ThrowsInvalidArgument([&] {
        _ZN7WebCore11DisplayList12PutImageDataC2ENS_22AlphaPremultiplicationEON3WTF3RefINS_9ImageDataENS3_13DumbPtrTraitsIS5_EEEERKNS_7IntRectERKNS_8IntPointES2_(
            item, AlphaPremultiplication::Premultiplied, &reference, nullptr, &g_destPoint, AlphaPremultiplication::Premultiplied);
    }));
    Require(ThrowsInvalidArgument([&] {
        _ZN7WebCore11DisplayList12PutImageDataC2ENS_22AlphaPremultiplicationEON3WTF3RefINS_9ImageDataENS3_13DumbPtrTraitsIS5_EEEERKNS_7IntRectERKNS_8IntPointES2_(
            item, AlphaPremultiplication::Premultiplied, &reference, &g_srcRect, nullptr, AlphaPremultiplication::Premultiplied);
    }));
    Require(reference == &imageData);
    Require(ThrowsInvalidArgument([] { _ZN7WebCore11DisplayList12PutImageDataD0Ev(nullptr); }));
    Require(ThrowsInvalidArgument([] { _ZN7WebCore11DisplayList12PutImageDataD1Ev(nullptr); }));
    Require(ThrowsInvalidArgument([] { _ZN7WebCore11DisplayList12PutImageDataD2Ev(nullptr); }));
}

}

int main() {
    try {
        TestItem();
        TestCopyConstructor();
        TestNull();
    } catch (const std::exception& error) {
        std::fprintf(stderr, "DisplayList::PutImageData test failed: %s\n", error.what());
        return 1;
    }
    std::puts("DisplayList::PutImageData tests passed.");
    return 0;
}
