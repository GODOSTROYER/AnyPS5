#pragma once

#include "SceTypes.hpp"
#include "prx/libSceNKWebKit/src/WebCoreTypes.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace NKWebKit::WebCoreAbi {

struct LegacyExtendedColor {
    unsigned refCount;
    std::array<float, 4> components;
    std::uint8_t colorSpace;
};

static_assert(sizeof(LegacyExtendedColor) == 24);
static_assert(alignof(LegacyExtendedColor) == 4);
static_assert(offsetof(LegacyExtendedColor, components) == 4);
static_assert(offsetof(LegacyExtendedColor, colorSpace) == 20);

struct LegacyColor {
    std::uint64_t colorData;
};

inline constexpr std::uint64_t kLegacyInvalidInlineColor = 0x1;
inline constexpr std::uint64_t kLegacyValidInlineColor = 0x3;

static_assert(sizeof(LegacyColor) == 8);

struct LegacyGradientColorStop {
    float offset;
    LegacyColor color;
};

static_assert(sizeof(LegacyGradientColorStop) == 16);
static_assert(alignof(LegacyGradientColorStop) == 8);
static_assert(offsetof(LegacyGradientColorStop, color) == 8);

inline constexpr unsigned kLegacyGradientColorStopInlineCapacity = 2;
inline constexpr std::size_t kLegacyGradientColorStopMinCapacity = 16;

struct LegacyGradientColorStopVector {
    LegacyGradientColorStop* buffer;
    unsigned capacity;
    unsigned size;
    alignas(LegacyGradientColorStop) std::array<unsigned char, kLegacyGradientColorStopInlineCapacity * sizeof(LegacyGradientColorStop)> inlineBuffer;

    LegacyGradientColorStop* InlineBuffer() {
        return reinterpret_cast<LegacyGradientColorStop*>(inlineBuffer.data());
    }
};

static_assert(sizeof(LegacyGradientColorStopVector) == 48);
static_assert(alignof(LegacyGradientColorStopVector) == 8);
static_assert(offsetof(LegacyGradientColorStopVector, capacity) == 8);
static_assert(offsetof(LegacyGradientColorStopVector, size) == 12);
static_assert(offsetof(LegacyGradientColorStopVector, inlineBuffer) == 16);

struct LegacyGradientLinearData {
    WebCore::FloatPoint point0;
    WebCore::FloatPoint point1;
};

struct LegacyGradientRadialData {
    WebCore::FloatPoint point0;
    WebCore::FloatPoint point1;
    float startRadius;
    float endRadius;
    float aspectRatio;
};

struct LegacyGradientConicData {
    WebCore::FloatPoint point0;
    float angleRadians;
};

static_assert(sizeof(LegacyGradientLinearData) == 16);
static_assert(sizeof(LegacyGradientRadialData) == 28);
static_assert(sizeof(LegacyGradientConicData) == 12);

inline constexpr signed char kLegacyGradientLinearIndex = 0;
inline constexpr signed char kLegacyGradientRadialIndex = 1;
inline constexpr signed char kLegacyGradientConicIndex = 2;
inline constexpr signed char kLegacyGradientValuelessIndex = -1;

struct LegacyGradientData {
    alignas(4) std::array<unsigned char, sizeof(LegacyGradientRadialData)> storage;
    signed char index;
};

static_assert(sizeof(LegacyGradientData) == 32);
static_assert(alignof(LegacyGradientData) == 4);
static_assert(offsetof(LegacyGradientData, index) == 28);

struct LegacyGradient {
    unsigned refCount;
    LegacyGradientData data;
    LegacyGradientColorStopVector stops;
    bool stopsSorted;
    std::uint8_t spreadMethod;
    unsigned cachedHash;
    WebCore::AffineTransform gradientSpaceTransformation;
};

static_assert(sizeof(LegacyGradient) == 144);
static_assert(alignof(LegacyGradient) == 8);
static_assert(offsetof(LegacyGradient, data) == 4);
static_assert(offsetof(LegacyGradient, stops) == 40);
static_assert(offsetof(LegacyGradient, stopsSorted) == 88);
static_assert(offsetof(LegacyGradient, spreadMethod) == 89);
static_assert(offsetof(LegacyGradient, cachedHash) == 92);
static_assert(offsetof(LegacyGradient, gradientSpaceTransformation) == 96);

}
