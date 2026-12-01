#pragma once

#include "prx/libSceNKWebKit/src/WtfVector.hpp"

#include <cstddef>
#include <type_traits>

namespace NKWebKit::WebCoreAbi {

struct AnimationValue {
    const void* vptr;
    double keyTime;
    void* timingFunction;
};

struct KeyframeValueList {
    WtfAbi::Vector<const AnimationValue*> values;
    int property;
};

static_assert(sizeof(AnimationValue) == 24);
static_assert(offsetof(AnimationValue, keyTime) == 8);
static_assert(offsetof(AnimationValue, timingFunction) == 16);
static_assert(sizeof(WtfAbi::Vector<const AnimationValue*>) == 16);
static_assert(offsetof(WtfAbi::Vector<const AnimationValue*>, buffer) == 0);
static_assert(offsetof(WtfAbi::Vector<const AnimationValue*>, capacity) == 8);
static_assert(offsetof(WtfAbi::Vector<const AnimationValue*>, size) == 12);
static_assert(sizeof(KeyframeValueList) == 24);
static_assert(offsetof(KeyframeValueList, values) == 0);
static_assert(offsetof(KeyframeValueList, property) == 16);
static_assert(std::is_standard_layout_v<KeyframeValueList>);

}  // namespace NKWebKit::WebCoreAbi
