#pragma once

#include "SceTypes.hpp"
#include "prx/libSceNKWebKit/src/PasteboardImageAbi.hpp"
#include "prx/libSceNKWebKit/src/WebCoreTypes.hpp"
#include "prx/libSceNKWebKit/src/WtfParkingLotAbi.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace NKWebKit::WebCoreAbi {

inline constexpr unsigned RenderingResourceDeletingDestructorSlot = 1;
inline constexpr unsigned ImageBufferDeletingDestructorSlot = 1;

struct LegacyPattern {
    unsigned refCount;
    LegacyImage* tileImage;
    WebCore::AffineTransform patternSpaceTransformation;
    bool repeatX;
    bool repeatY;
};

static_assert(sizeof(LegacyPattern) == 72);
static_assert(alignof(LegacyPattern) == 8);
static_assert(offsetof(LegacyPattern, tileImage) == 8);
static_assert(offsetof(LegacyPattern, patternSpaceTransformation) == 16);
static_assert(offsetof(LegacyPattern, repeatX) == 64);
static_assert(offsetof(LegacyPattern, repeatY) == 65);

struct ThreadSafeWeakPtrControlBlock {
    WtfAbi::Lock lock;
    std::size_t strongReferenceCount;
    std::size_t weakReferenceCount;
    void* object;
};

static_assert(sizeof(ThreadSafeWeakPtrControlBlock) == 32);
static_assert(offsetof(ThreadSafeWeakPtrControlBlock, strongReferenceCount) == 8);
static_assert(offsetof(ThreadSafeWeakPtrControlBlock, weakReferenceCount) == 16);
static_assert(offsetof(ThreadSafeWeakPtrControlBlock, object) == 24);

struct RenderingResourceHeader {
    const void* const* vtable;
    ThreadSafeWeakPtrControlBlock* controlBlock;
};

static_assert(offsetof(RenderingResourceHeader, controlBlock) == 8);

struct ImageBufferHeader {
    const void* const* vtable;
    std::uint32_t refCount;
};

static_assert(offsetof(ImageBufferHeader, refCount) == 8);

inline constexpr std::uint8_t kSourceImageNativeImageIndex = 0;
inline constexpr std::uint8_t kSourceImageImageBufferIndex = 1;
inline constexpr std::uint8_t kSourceImageIdentifierIndex = 2;
inline constexpr std::uint8_t kSourceImageValuelessIndex = 0xFF;

struct SourceImageVariant {
    std::uint64_t storage;
    std::uint8_t index;
    std::array<std::uint8_t, 7> padding;
};

static_assert(sizeof(SourceImageVariant) == 16);
static_assert(offsetof(SourceImageVariant, index) == 8);

struct OptionalSourceImageVariant {
    SourceImageVariant value;
    std::uint8_t engaged;
    std::array<std::uint8_t, 7> padding;
};

static_assert(sizeof(OptionalSourceImageVariant) == 24);
static_assert(offsetof(OptionalSourceImageVariant, engaged) == 16);

struct SourceImage {
    SourceImageVariant imageVariant;
    OptionalSourceImageVariant transformedImageVariant;
};

static_assert(sizeof(SourceImage) == 40);
static_assert(offsetof(SourceImage, transformedImageVariant) == 16);

struct PatternParameters {
    bool repeatX;
    bool repeatY;
    WebCore::AffineTransform patternSpaceTransform;
};

static_assert(sizeof(PatternParameters) == 56);
static_assert(offsetof(PatternParameters, repeatY) == 1);
static_assert(offsetof(PatternParameters, patternSpaceTransform) == 8);

struct Pattern {
    unsigned refCount;
    SourceImage tileImage;
    PatternParameters parameters;
};

static_assert(sizeof(Pattern) == 104);
static_assert(alignof(Pattern) == 8);
static_assert(offsetof(Pattern, tileImage) == 8);
static_assert(offsetof(Pattern, parameters) == 48);

}
