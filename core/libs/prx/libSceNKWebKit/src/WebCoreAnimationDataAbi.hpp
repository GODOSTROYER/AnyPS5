#pragma once

#include "prx/libc/include/general/VabiMacros.hpp"
#include "prx/libSceNKWebKit/src/WtfStringAbi.hpp"

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace NKWebKit::WebCoreAbi {

struct TimingFunction;

struct TimingFunctionVtable {
    void* clone;
    void (APS5_VABI* completeDestructor)(TimingFunction* self);
    void (APS5_VABI* deletingDestructor)(TimingFunction* self);
    void* type;
    void* equals;
};

struct TimingFunction {
    const TimingFunctionVtable* vptr;
    unsigned refCount;
};

enum class AnimatablePropertyIndex : std::uint8_t { CSSPropertyID = 0, AtomString = 1, Valueless = 0xFF };

struct AnimatableProperty {
    union {
        std::uint16_t propertyID;
        WtfAbi::StringImpl* atom;
    };
    std::uint8_t index;
    std::uint8_t padding[7];
};

struct AnimationTransitionProperty {
    std::uint8_t mode;
    std::uint8_t padding[7];
    AnimatableProperty animatableProperty;
};

struct AnimationName {
    WtfAbi::StringImpl* string;
    bool isIdentifier;
    std::uint8_t padding[7];
};

constexpr std::uint8_t kAnimationDirectionShift = 0;
constexpr std::uint8_t kAnimationFillModeShift = 2;
constexpr std::uint8_t kAnimationPlayStateShift = 4;
constexpr std::uint8_t kAnimationCompositeOperationShift = 6;

constexpr std::uint8_t kAnimationDelaySet = 1u << 0;
constexpr std::uint8_t kAnimationDirectionSet = 1u << 1;
constexpr std::uint8_t kAnimationDurationSet = 1u << 2;
constexpr std::uint8_t kAnimationFillModeSet = 1u << 3;
constexpr std::uint8_t kAnimationIterationCountSet = 1u << 4;
constexpr std::uint8_t kAnimationNameSet = 1u << 5;
constexpr std::uint8_t kAnimationPlayStateSet = 1u << 6;
constexpr std::uint8_t kAnimationPropertySet = 1u << 7;

constexpr std::uint8_t kAnimationTimingFunctionSet = 1u << 0;
constexpr std::uint8_t kAnimationCompositeOperationSet = 1u << 1;
constexpr std::uint8_t kAnimationIsNone = 1u << 2;
constexpr std::uint8_t kAnimationDelayFilled = 1u << 3;
constexpr std::uint8_t kAnimationDirectionFilled = 1u << 4;
constexpr std::uint8_t kAnimationDurationFilled = 1u << 5;
constexpr std::uint8_t kAnimationFillModeFilled = 1u << 6;
constexpr std::uint8_t kAnimationIterationCountFilled = 1u << 7;

constexpr std::uint8_t kAnimationPlayStateFilled = 1u << 0;
constexpr std::uint8_t kAnimationPropertyFilled = 1u << 1;
constexpr std::uint8_t kAnimationTimingFunctionFilled = 1u << 2;
constexpr std::uint8_t kAnimationCompositeOperationFilled = 1u << 3;

struct Animation {
    unsigned refCount;
    std::uint8_t refCountPadding[4];
    AnimationTransitionProperty property;
    AnimationName name;
    double iterationCount;
    double delay;
    double duration;
    double playbackRate;
    TimingFunction* timingFunction;
    TimingFunction* defaultTimingFunctionForKeyframes;
    std::int8_t nameStyleScopeOrdinal;
    std::uint8_t enumBits;
    std::uint8_t setFlags;
    std::uint8_t setAndFilledFlags;
    std::uint8_t filledFlags;
    std::uint8_t tailPadding[3];
};

static_assert(sizeof(TimingFunctionVtable) == 40);
static_assert(offsetof(TimingFunctionVtable, completeDestructor) == 8);
static_assert(offsetof(TimingFunctionVtable, deletingDestructor) == 16);
static_assert(sizeof(TimingFunction) == 16);
static_assert(offsetof(TimingFunction, refCount) == 8);
static_assert(sizeof(AnimatableProperty) == 16);
static_assert(alignof(AnimatableProperty) == 8);
static_assert(offsetof(AnimatableProperty, index) == 8);
static_assert(sizeof(AnimationTransitionProperty) == 24);
static_assert(offsetof(AnimationTransitionProperty, animatableProperty) == 8);
static_assert(sizeof(AnimationName) == 16);
static_assert(offsetof(AnimationName, isIdentifier) == 8);
static_assert(sizeof(Animation) == 104);
static_assert(alignof(Animation) == 8);
static_assert(offsetof(Animation, property) == 8);
static_assert(offsetof(Animation, name) == 32);
static_assert(offsetof(Animation, iterationCount) == 48);
static_assert(offsetof(Animation, delay) == 56);
static_assert(offsetof(Animation, duration) == 64);
static_assert(offsetof(Animation, playbackRate) == 72);
static_assert(offsetof(Animation, timingFunction) == 80);
static_assert(offsetof(Animation, defaultTimingFunctionForKeyframes) == 88);
static_assert(offsetof(Animation, nameStyleScopeOrdinal) == 96);
static_assert(offsetof(Animation, enumBits) == 97);
static_assert(offsetof(Animation, setFlags) == 98);
static_assert(offsetof(Animation, setAndFilledFlags) == 99);
static_assert(offsetof(Animation, filledFlags) == 100);
static_assert(std::is_trivially_copyable_v<Animation>);

}  // namespace NKWebKit::WebCoreAbi
