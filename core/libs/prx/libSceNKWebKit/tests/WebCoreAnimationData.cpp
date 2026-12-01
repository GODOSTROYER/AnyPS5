#include "prx/libc/include/general/VabiMacros.hpp"
#include "prx/libSceNKWebKit/include/WebCoreAnimationDataExports.hpp"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>

using namespace NKWebKit::WebCoreAbi;
using NKWebKit::WtfAbi::StringImpl;

static void Check(bool value, int line) {
    if (!value) {
        std::fprintf(stderr, "animation check failed at line %d\n", line);
        std::fflush(stderr);
        std::_Exit(1);
    }
}
#define Require(value) Check((value), __LINE__)

#ifndef _WIN32
struct UpstreamBits {
    std::int8_t m_nameStyleScopeOrdinal;
    unsigned m_direction : 2;
    unsigned m_fillMode : 2;
    unsigned m_playState : 2;
    unsigned m_compositeOperation : 2;
    bool m_delaySet : 1;
    bool m_directionSet : 1;
    bool m_durationSet : 1;
    bool m_fillModeSet : 1;
    bool m_iterationCountSet : 1;
    bool m_nameSet : 1;
    bool m_playStateSet : 1;
    bool m_propertySet : 1;
    bool m_timingFunctionSet : 1;
    bool m_compositeOperationSet : 1;
    bool m_isNone : 1;
    bool m_delayFilled : 1;
    bool m_directionFilled : 1;
    bool m_durationFilled : 1;
    bool m_fillModeFilled : 1;
    bool m_iterationCountFilled : 1;
    bool m_playStateFilled : 1;
    bool m_propertyFilled : 1;
    bool m_timingFunctionFilled : 1;
    bool m_compositeOperationFilled : 1;
};

static_assert(sizeof(UpstreamBits) == 8);

template <typename TSetter>
static void RequireBit(TSetter setter, std::size_t byte, std::uint8_t mask, int line) {
    UpstreamBits bits;
    std::memset(&bits, 0, sizeof(bits));
    setter(bits);
    unsigned char bytes[sizeof(UpstreamBits)];
    std::memcpy(bytes, &bits, sizeof(bits));
    for (std::size_t i = 0; i < sizeof(bytes); ++i) Check(bytes[i] == (i == byte ? mask : 0), line);
}
#define Bit(field, value, byte, mask) RequireBit([](UpstreamBits& bits) { bits.field = value; }, (byte), (mask), __LINE__)

static void RequireUpstreamBitLayout() {
    constexpr std::size_t base = offsetof(Animation, nameStyleScopeOrdinal);
    Bit(m_direction, 3, offsetof(Animation, enumBits) - base, 3u << kAnimationDirectionShift);
    Bit(m_fillMode, 3, offsetof(Animation, enumBits) - base, 3u << kAnimationFillModeShift);
    Bit(m_playState, 3, offsetof(Animation, enumBits) - base, 3u << kAnimationPlayStateShift);
    Bit(m_compositeOperation, 3, offsetof(Animation, enumBits) - base, 3u << kAnimationCompositeOperationShift);
    const std::size_t set = offsetof(Animation, setFlags) - base;
    Bit(m_delaySet, true, set, kAnimationDelaySet);
    Bit(m_directionSet, true, set, kAnimationDirectionSet);
    Bit(m_durationSet, true, set, kAnimationDurationSet);
    Bit(m_fillModeSet, true, set, kAnimationFillModeSet);
    Bit(m_iterationCountSet, true, set, kAnimationIterationCountSet);
    Bit(m_nameSet, true, set, kAnimationNameSet);
    Bit(m_playStateSet, true, set, kAnimationPlayStateSet);
    Bit(m_propertySet, true, set, kAnimationPropertySet);
    const std::size_t mixed = offsetof(Animation, setAndFilledFlags) - base;
    Bit(m_timingFunctionSet, true, mixed, kAnimationTimingFunctionSet);
    Bit(m_compositeOperationSet, true, mixed, kAnimationCompositeOperationSet);
    Bit(m_isNone, true, mixed, kAnimationIsNone);
    Bit(m_delayFilled, true, mixed, kAnimationDelayFilled);
    Bit(m_directionFilled, true, mixed, kAnimationDirectionFilled);
    Bit(m_durationFilled, true, mixed, kAnimationDurationFilled);
    Bit(m_fillModeFilled, true, mixed, kAnimationFillModeFilled);
    Bit(m_iterationCountFilled, true, mixed, kAnimationIterationCountFilled);
    const std::size_t filled = offsetof(Animation, filledFlags) - base;
    Bit(m_playStateFilled, true, filled, kAnimationPlayStateFilled);
    Bit(m_propertyFilled, true, filled, kAnimationPropertyFilled);
    Bit(m_timingFunctionFilled, true, filled, kAnimationTimingFunctionFilled);
    Bit(m_compositeOperationFilled, true, filled, kAnimationCompositeOperationFilled);
}
#endif

static int deletedCount = 0;
static TimingFunction* deletedOrder[4];

static void APS5_VABI CompleteDestructor(TimingFunction*) {
    std::_Exit(2);
}

static void APS5_VABI DeletingDestructor(TimingFunction* self) {
    deletedOrder[deletedCount++] = self;
}

static const TimingFunctionVtable timingFunctionVtable{nullptr, CompleteDestructor, DeletingDestructor, nullptr, nullptr};

static StringImpl MakeString(unsigned refCount, unsigned flags) {
    return StringImpl{refCount, 0, "", flags};
}

static Animation MakeAnimation() {
    Animation animation;
    std::memset(&animation, 0, sizeof(animation));
    animation.refCount = 1;
    animation.iterationCount = 1.0;
    animation.playbackRate = 1.0;
    return animation;
}

static const auto destructors = {&_ZN7WebCore9AnimationD1Ev, &_ZN7WebCore9AnimationD2Ev};

template <typename TException, typename TFunction>
static bool Throws(TFunction function) {
    try {
        function();
    } catch (const TException&) {
        return true;
    }
    return false;
}

int main() {
#ifndef _WIN32
    RequireUpstreamBitLayout();
#endif
    for (const auto construct : {&_ZN7WebCore9AnimationC1Ev, &_ZN7WebCore9AnimationC2Ev}) {
        Animation animation = MakeAnimation();
        Require(Throws<std::runtime_error>([construct, &animation] { construct(&animation); }));
    }
    for (const auto destroy : destructors) {
        Animation animation = MakeAnimation();
        destroy(&animation);
        Require(animation.timingFunction == nullptr && animation.defaultTimingFunctionForKeyframes == nullptr && animation.name.string == nullptr);

        TimingFunction shared{&timingFunctionVtable, 3};
        TimingFunction last{&timingFunctionVtable, 1};
        TimingFunction lastDefault{&timingFunctionVtable, 1};
        StringImpl name = MakeString(6, 0);
        StringImpl atom = MakeString(4, 16);
        StringImpl staticName = MakeString(3, 16);
        animation = MakeAnimation();
        animation.timingFunction = &shared;
        animation.defaultTimingFunctionForKeyframes = &shared;
        animation.name.string = &name;
        animation.property.animatableProperty.atom = &atom;
        animation.property.animatableProperty.index = 1;
        deletedCount = 0;
        destroy(&animation);
        Require(deletedCount == 0 && shared.refCount == 1);
        Require(name.refCount == 4 && atom.refCount == 2);
        Require(animation.timingFunction == nullptr && animation.defaultTimingFunctionForKeyframes == nullptr);
        Require(animation.name.string == nullptr && animation.property.animatableProperty.atom == nullptr);

        animation = MakeAnimation();
        animation.timingFunction = &last;
        animation.defaultTimingFunctionForKeyframes = &lastDefault;
        animation.name.string = &staticName;
        animation.property.animatableProperty.propertyID = 0x1234;
        animation.property.animatableProperty.index = 0;
        destroy(&animation);
        Require(deletedCount == 2 && deletedOrder[0] == &lastDefault && deletedOrder[1] == &last);
        Require(last.refCount == 1 && lastDefault.refCount == 1);
        Require(staticName.refCount == 1);
        Require(animation.property.animatableProperty.propertyID == 0x1234);

        animation = MakeAnimation();
        animation.property.animatableProperty.atom = &atom;
        animation.property.animatableProperty.index = 0xFF;
        destroy(&animation);
        Require(atom.refCount == 2 && animation.property.animatableProperty.atom == &atom);

        TimingFunction pending{&timingFunctionVtable, 2};
        StringImpl lastAtom = MakeString(2, 16);
        animation = MakeAnimation();
        animation.timingFunction = &pending;
        animation.property.animatableProperty.atom = &lastAtom;
        animation.property.animatableProperty.index = 1;
        Require(Throws<std::runtime_error>([destroy, &animation] { destroy(&animation); }));
        Require(pending.refCount == 2 && animation.timingFunction == &pending && lastAtom.refCount == 2);
        animation.property.animatableProperty.index = 0;
        animation.name.string = &lastAtom;
        Require(Throws<std::runtime_error>([destroy, &animation] { destroy(&animation); }));
        Require(pending.refCount == 2 && animation.name.string == &lastAtom);

        StringImpl aliasedAtom = MakeString(4, 16);
        animation = MakeAnimation();
        animation.timingFunction = &pending;
        animation.name.string = &aliasedAtom;
        animation.property.animatableProperty.atom = &aliasedAtom;
        animation.property.animatableProperty.index = 1;
        Require(Throws<std::runtime_error>([destroy, &animation] { destroy(&animation); }));
        Require(aliasedAtom.refCount == 4 && pending.refCount == 2);
        Require(animation.name.string == &aliasedAtom && animation.property.animatableProperty.atom == &aliasedAtom);
        aliasedAtom.refCount = 6;
        animation.timingFunction = nullptr;
        destroy(&animation);
        Require(aliasedAtom.refCount == 2 && animation.name.string == nullptr && animation.property.animatableProperty.atom == nullptr);

        StringImpl external = MakeString(2, 3);
        animation = MakeAnimation();
        animation.name.string = &external;
        Require(Throws<std::runtime_error>([destroy, &animation] { destroy(&animation); }));
        Require(external.refCount == 2 && animation.name.string == &external);

        struct SubstringImpl {
            StringImpl impl;
            StringImpl* base;
        };
        static_assert(offsetof(SubstringImpl, base) == 24);
        StringImpl substringBase = MakeString(4, 16);
        SubstringImpl substring{MakeString(2, 2), &substringBase};
        animation = MakeAnimation();
        animation.name.string = &substring.impl;
        animation.property.animatableProperty.atom = &substringBase;
        animation.property.animatableProperty.index = 1;
        Require(Throws<std::runtime_error>([destroy, &animation] { destroy(&animation); }));
        Require(substring.impl.refCount == 2 && substringBase.refCount == 4);
        Require(animation.name.string == &substring.impl && animation.property.animatableProperty.atom == &substringBase);

        StringImpl released = MakeString(0, 0);
        animation = MakeAnimation();
        animation.timingFunction = &pending;
        animation.name.string = &released;
        Require(Throws<std::invalid_argument>([destroy, &animation] { destroy(&animation); }));
        Require(pending.refCount == 2 && animation.name.string == &released);

        TimingFunction aliasedBroken{nullptr, 2};
        animation = MakeAnimation();
        animation.timingFunction = &aliasedBroken;
        animation.defaultTimingFunctionForKeyframes = &aliasedBroken;
        Require(Throws<std::invalid_argument>([destroy, &animation] { destroy(&animation); }));
        Require(aliasedBroken.refCount == 2 && animation.timingFunction == &aliasedBroken);
        TimingFunction overReleased{&timingFunctionVtable, 1};
        animation.timingFunction = &overReleased;
        animation.defaultTimingFunctionForKeyframes = &overReleased;
        Require(Throws<std::invalid_argument>([destroy, &animation] { destroy(&animation); }));
        Require(overReleased.refCount == 1);
        TimingFunction aliased{&timingFunctionVtable, 2};
        animation = MakeAnimation();
        animation.timingFunction = &aliased;
        animation.defaultTimingFunctionForKeyframes = &aliased;
        deletedCount = 0;
        destroy(&animation);
        Require(deletedCount == 1 && deletedOrder[0] == &aliased && aliased.refCount == 1);

        animation = MakeAnimation();
        animation.property.animatableProperty.index = 2;
        Require(Throws<std::invalid_argument>([destroy, &animation] { destroy(&animation); }));
        TimingFunction broken{nullptr, 1};
        animation = MakeAnimation();
        animation.timingFunction = &pending;
        animation.defaultTimingFunctionForKeyframes = &broken;
        Require(Throws<std::invalid_argument>([destroy, &animation] { destroy(&animation); }));
        Require(pending.refCount == 2);
        Require(Throws<std::invalid_argument>([destroy] { destroy(nullptr); }));
    }
    return 0;
}
