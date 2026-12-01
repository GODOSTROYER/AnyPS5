#include "prx/libc/include/general/VabiMacros.hpp"
#include "prx/libSceNKWebKit/include/WebCorePatternExports.hpp"
#include "prx/libSceNKWebKit/include/WtfExports.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>

using NKWebKit::WebCoreAbi::ImageBufferHeader;
using NKWebKit::WebCoreAbi::LegacyImage;
using NKWebKit::WebCoreAbi::LegacyPattern;
using NKWebKit::WebCoreAbi::LegacyPatternRef;
using NKWebKit::WebCoreAbi::Pattern;
using NKWebKit::WebCoreAbi::RenderingResourceHeader;
using NKWebKit::WebCoreAbi::SourceImageVariant;
using NKWebKit::WebCoreAbi::ThreadSafeWeakPtrControlBlock;

static void Check(bool value, int line) {
    if (!value) {
        std::fprintf(stderr, "WebCore::Pattern check failed at line %d\n", line);
        std::abort();
    }
}
#define Require(value) Check((value), __LINE__)

template<typename Action>
static bool ThrowsInvalidArgument(Action action) {
    try {
        action();
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

static constexpr auto Create = &_ZN7WebCore7Pattern6createEON3WTF3RefINS_5ImageENS1_13DumbPtrTraitsIS3_EEEEbb;
static constexpr auto SetPatternSpaceTransform = &_ZN7WebCore7Pattern24setPatternSpaceTransformERKNS_15AffineTransformE;

static int deletedImages = 0;
static int deletedResources = 0;
static int deletedBuffers = 0;
static void* lastDeleted = nullptr;

static void APS5_VABI DeleteImage(void* self) {
    ++deletedImages;
    lastDeleted = self;
}

static void APS5_VABI DeleteResource(void* self) {
    ++deletedResources;
    lastDeleted = self;
}

static void APS5_VABI DeleteBuffer(void* self) {
    ++deletedBuffers;
    lastDeleted = self;
}

static const void* const imageVtable[] = {nullptr, reinterpret_cast<const void*>(&DeleteImage)};
static const void* const resourceVtable[] = {nullptr, reinterpret_cast<const void*>(&DeleteResource)};
static const void* const bufferVtable[] = {nullptr, reinterpret_cast<const void*>(&DeleteBuffer)};

static void TestLegacyCreate() {
    LegacyImage image{imageVtable, 2};
    LegacyImage* tile = &image;
    {
        const LegacyPatternRef pattern = Create(&tile, true, false);
        Require(tile == nullptr);
        Require(pattern.ptr->refCount == 1 && pattern.ptr->tileImage == &image);
        Require(pattern.ptr->repeatX && !pattern.ptr->repeatY);
        const double identity[6] = {1, 0, 0, 1, 0, 0};
        for (int i = 0; i < 6; ++i) Require(pattern.ptr->patternSpaceTransformation.m_transform[i] == identity[i]);
        WebCore::AffineTransform transform{};
        transform.m_transform = {2, 3, 4, 5, 6, 7};
        SetPatternSpaceTransform(pattern.ptr, &transform);
        for (int i = 0; i < 6; ++i) Require(pattern.ptr->patternSpaceTransformation.m_transform[i] == transform.m_transform[i]);
        Require(ThrowsInvalidArgument([&] { SetPatternSpaceTransform(nullptr, &transform); }));
        Require(ThrowsInvalidArgument([&] { SetPatternSpaceTransform(pattern.ptr, nullptr); }));
    }
    Require(image.refCount == 1 && deletedImages == 0);
    tile = &image;
    {
        const LegacyPatternRef pattern = Create(&tile, false, true);
        Require(!pattern.ptr->repeatX && pattern.ptr->repeatY);
    }
    Require(deletedImages == 1 && lastDeleted == &image);
    tile = nullptr;
    {
        const LegacyPatternRef pattern = Create(&tile, false, false);
        Require(pattern.ptr->tileImage == nullptr);
    }
    Require(ThrowsInvalidArgument([] { const LegacyPatternRef pattern = Create(nullptr, true, true); }));
}

static Pattern MakePattern(std::uint8_t index, std::uint64_t storage) {
    Pattern pattern{};
    pattern.refCount = 1;
    pattern.tileImage.imageVariant.storage = storage;
    pattern.tileImage.imageVariant.index = index;
    return pattern;
}

static std::uint64_t Address(void* pointer) {
    return static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(pointer));
}

static ThreadSafeWeakPtrControlBlock* NewControlBlock(std::size_t strong, std::size_t weak, void* object) {
    auto* block = static_cast<ThreadSafeWeakPtrControlBlock*>(_ZN3WTF10fastMallocEm(sizeof(ThreadSafeWeakPtrControlBlock)));
    *block = ThreadSafeWeakPtrControlBlock{{0}, strong, weak, object};
    return block;
}

static void TestNativeImage() {
    RenderingResourceHeader image{resourceVtable, nullptr};
    image.controlBlock = NewControlBlock(2, 0, &image);
    Pattern pattern = MakePattern(0, Address(&image));
    _ZN7WebCore7PatternD1Ev(&pattern);
    Require(image.controlBlock->strongReferenceCount == 1 && image.controlBlock->lock.byte == 0 && deletedResources == 0);

    _ZN7WebCore7PatternD2Ev(&pattern);
    Require(deletedResources == 1 && lastDeleted == &image);

    ThreadSafeWeakPtrControlBlock* weakBlock = NewControlBlock(1, 1, &image);
    image.controlBlock = weakBlock;
    pattern = MakePattern(0, Address(&image));
    _ZN7WebCore7PatternD1Ev(&pattern);
    Require(deletedResources == 2 && weakBlock->object == nullptr && weakBlock->strongReferenceCount == 0 && weakBlock->lock.byte == 0);
    _ZN3WTF8fastFreeEPv(weakBlock);

    pattern = MakePattern(0, 0);
    _ZN7WebCore7PatternD1Ev(&pattern);
    Require(deletedResources == 2);

    image.controlBlock = nullptr;
    pattern = MakePattern(0, Address(&image));
    Require(ThrowsInvalidArgument([&] { _ZN7WebCore7PatternD1Ev(&pattern); }));
}

static void TestImageBuffer() {
    ImageBufferHeader buffer{bufferVtable, 2};
    Pattern pattern = MakePattern(1, Address(&buffer));
    _ZN7WebCore7PatternD1Ev(&pattern);
    Require(buffer.refCount == 1 && deletedBuffers == 0);
    _ZN7WebCore7PatternD1Ev(&pattern);
    Require(buffer.refCount == 1 && deletedBuffers == 1 && lastDeleted == &buffer);

    ImageBufferHeader noDestructor{nullptr, 1};
    pattern = MakePattern(1, Address(&noDestructor));
    Require(ThrowsInvalidArgument([&] { _ZN7WebCore7PatternD1Ev(&pattern); }));
}

static void TestVariantShapes() {
    Pattern pattern = MakePattern(2, 0x1234);
    _ZN7WebCore7PatternD1Ev(&pattern);
    pattern = MakePattern(0xFF, 0);
    _ZN7WebCore7PatternD1Ev(&pattern);

    ImageBufferHeader first{bufferVtable, 3};
    ImageBufferHeader second{bufferVtable, 3};
    pattern = MakePattern(1, Address(&first));
    pattern.tileImage.transformedImageVariant.value = SourceImageVariant{Address(&second), 1, {}};
    pattern.tileImage.transformedImageVariant.engaged = 1;
    _ZN7WebCore7PatternD2Ev(&pattern);
    Require(first.refCount == 2 && second.refCount == 2);

    pattern.tileImage.transformedImageVariant.engaged = 0;
    pattern.tileImage.transformedImageVariant.value.index = 9;
    _ZN7WebCore7PatternD2Ev(&pattern);
    Require(first.refCount == 1 && second.refCount == 2);

    pattern.tileImage.transformedImageVariant.engaged = 1;
    Require(ThrowsInvalidArgument([&] { _ZN7WebCore7PatternD1Ev(&pattern); }));
    pattern.tileImage.transformedImageVariant.engaged = 2;
    Require(ThrowsInvalidArgument([&] { _ZN7WebCore7PatternD1Ev(&pattern); }));
    pattern.tileImage.transformedImageVariant.engaged = 0;
    pattern.tileImage.imageVariant.index = 3;
    Require(ThrowsInvalidArgument([&] { _ZN7WebCore7PatternD1Ev(&pattern); }));
    Require(first.refCount == 1 && second.refCount == 2);

    Require(ThrowsInvalidArgument([] { _ZN7WebCore7PatternD1Ev(nullptr); }));
    Require(ThrowsInvalidArgument([] { _ZN7WebCore7PatternD2Ev(nullptr); }));
}

int main() {
    TestLegacyCreate();
    TestNativeImage();
    TestImageBuffer();
    TestVariantShapes();
    std::puts("WebCore::Pattern tests passed");
    return 0;
}
