// Derived from https://github.com/WebKit/WebKit/blob/c55364d53f971f63a709976f168d932d558b8909/Source/WebCore/platform/graphics/Gradient.cpp
/*
 * Copyright (C) 2006, 2007, 2008, 2010 Apple Inc. All rights reserved.
 * Copyright (C) 2007 Alp Toker <alp@atoker.com>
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

// Derived from https://github.com/WebKit/WebKit/blob/c55364d53f971f63a709976f168d932d558b8909/Source/WebCore/platform/graphics/Color.cpp
/*
 * Copyright (C) 2003-2020 Apple Inc. All rights reserved.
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

#include "prx/libSceNKWebKit/include/WebCoreGradientExports.hpp"
#include "prx/libSceNKWebKit/include/WtfExports.hpp"
#include "prx/libSceNKWebKit/src/WebCoreGradientAbi.hpp"
#include "prx/libSceNKWebKit/src/WebCoreTypes.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <new>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

using NKWebKit::WebCoreAbi::kLegacyGradientColorStopInlineCapacity;
using NKWebKit::WebCoreAbi::kLegacyGradientColorStopMinCapacity;
using NKWebKit::WebCoreAbi::kLegacyGradientConicIndex;
using NKWebKit::WebCoreAbi::kLegacyGradientLinearIndex;
using NKWebKit::WebCoreAbi::kLegacyGradientRadialIndex;
using NKWebKit::WebCoreAbi::kLegacyGradientValuelessIndex;
using NKWebKit::WebCoreAbi::kLegacyInvalidInlineColor;
using NKWebKit::WebCoreAbi::LegacyColor;
using NKWebKit::WebCoreAbi::LegacyExtendedColor;
using NKWebKit::WebCoreAbi::LegacyGradient;
using NKWebKit::WebCoreAbi::LegacyGradientColorStop;
using NKWebKit::WebCoreAbi::LegacyGradientColorStopVector;
using NKWebKit::WebCoreAbi::LegacyGradientConicData;
using NKWebKit::WebCoreAbi::LegacyGradientData;
using NKWebKit::WebCoreAbi::LegacyGradientLinearData;
using NKWebKit::WebCoreAbi::LegacyGradientRadialData;
using NKWebKit::WebCoreAbi::LegacyGradientRef;

using Stop = LegacyGradientColorStop;
using StopVector = LegacyGradientColorStopVector;

template<typename T>
T& Checked(T* pointer, const char* operation, const char* what) {
    if (!pointer) throw std::invalid_argument(std::string("WebCore::Gradient::") + operation + ": null " + what);
    return *pointer;
}

bool IsExtended(const LegacyColor& color) {
    return !(color.colorData & kLegacyInvalidInlineColor);
}

LegacyExtendedColor& Extended(const LegacyColor& color) {
    auto* extended = reinterpret_cast<LegacyExtendedColor*>(static_cast<std::uintptr_t>(color.colorData));
    if (!extended) throw std::invalid_argument("WebCore::Color: null ExtendedColor");
    return *extended;
}

void DerefExtended(LegacyExtendedColor& extended) {
    const unsigned remaining = extended.refCount - 1;
    if (!remaining) {
        _ZN3WTF8fastFreeEPv(&extended);
        return;
    }
    extended.refCount = remaining;
}

bool ExtendedColorsEqual(const LegacyColor& a, const LegacyColor& b) {
    if (IsExtended(a) && IsExtended(b)) {
        const LegacyExtendedColor& left = Extended(a);
        const LegacyExtendedColor& right = Extended(b);
        return left.colorSpace == right.colorSpace && left.components == right.components;
    }
    return false;
}

bool ColorsEqual(const LegacyColor& a, const LegacyColor& b) {
    if (IsExtended(a) || IsExtended(b)) return ExtendedColorsEqual(a, b);
    return a.colorData == b.colorData;
}

void DestroyColor(LegacyColor& color) {
    if (IsExtended(color)) DerefExtended(Extended(color));
}

void MoveAssignColor(LegacyColor& target, LegacyColor& source) {
    if (ColorsEqual(target, source)) return;
    if (IsExtended(target)) DerefExtended(Extended(target));
    target.colorData = source.colorData;
    source.colorData = kLegacyInvalidInlineColor;
}

void MoveConstructColor(LegacyColor* target, LegacyColor& source) {
    target->colorData = kLegacyInvalidInlineColor;
    MoveAssignColor(*target, source);
}

void MoveConstructStop(Stop* target, Stop& source) {
    target->offset = source.offset;
    MoveConstructColor(&target->color, source.color);
}

void MoveAssignStop(Stop& target, Stop& source) {
    target.offset = source.offset;
    MoveAssignColor(target.color, source.color);
}

void DestroyStop(Stop& stop) {
    DestroyColor(stop.color);
}

void SwapStops(Stop& a, Stop& b) {
    Stop temporary{};
    MoveConstructStop(&temporary, a);
    MoveAssignStop(a, b);
    MoveAssignStop(b, temporary);
    DestroyStop(temporary);
}

void MoveStops(Stop* source, Stop* sourceEnd, Stop* target) {
    while (source != sourceEnd) {
        MoveConstructStop(target, *source);
        DestroyStop(*source);
        ++target;
        ++source;
    }
}

Stop* Begin(StopVector& vector) {
    if (!vector.buffer && vector.size) throw std::invalid_argument("WTF::Vector<WebCore::Gradient::ColorStop>: null buffer with elements");
    return vector.buffer;
}

void AllocateBuffer(StopVector& vector, std::size_t newCapacity) {
    if (newCapacity > kLegacyGradientColorStopInlineCapacity) {
        if (newCapacity > std::numeric_limits<unsigned>::max() / sizeof(Stop))
            throw std::length_error("WTF::Vector<WebCore::Gradient::ColorStop>: capacity overflow");
        const std::size_t bytes = newCapacity * sizeof(Stop);
        auto* buffer = static_cast<Stop*>(_ZN3WTF10fastMallocEm(bytes));
        vector.capacity = static_cast<unsigned>(bytes / sizeof(Stop));
        vector.buffer = buffer;
        return;
    }
    vector.buffer = vector.InlineBuffer();
    vector.capacity = kLegacyGradientColorStopInlineCapacity;
}

void DeallocateBuffer(StopVector& vector, Stop* buffer) {
    if (buffer == vector.InlineBuffer()) return;
    if (!buffer) return;
    if (vector.buffer == buffer) {
        vector.buffer = nullptr;
        vector.capacity = 0;
    }
    _ZN3WTF8fastFreeEPv(buffer);
}

void ReserveCapacity(StopVector& vector, std::size_t newCapacity) {
    if (newCapacity <= vector.capacity) return;
    Stop* oldBuffer = Begin(vector);
    Stop* oldEnd = oldBuffer + vector.size;
    AllocateBuffer(vector, newCapacity);
    MoveStops(oldBuffer, oldEnd, vector.buffer);
    DeallocateBuffer(vector, oldBuffer);
}

void ExpandCapacity(StopVector& vector, std::size_t newMinCapacity) {
    const std::size_t capacity = vector.capacity;
    ReserveCapacity(vector, std::max(newMinCapacity, std::max(kLegacyGradientColorStopMinCapacity, capacity + capacity / 4 + 1)));
}

void Append(StopVector& vector, Stop& value) {
    Stop* begin = Begin(vector);
    if (vector.size != vector.capacity) {
        MoveConstructStop(begin + vector.size, value);
        ++vector.size;
        return;
    }
    const auto address = reinterpret_cast<std::uintptr_t>(&value);
    const auto first = reinterpret_cast<std::uintptr_t>(begin);
    const auto last = reinterpret_cast<std::uintptr_t>(begin + vector.size);
    Stop* source = &value;
    if (address < first || address >= last) {
        ExpandCapacity(vector, static_cast<std::size_t>(vector.size) + 1);
    } else {
        const std::size_t index = (address - first) / sizeof(Stop);
        ExpandCapacity(vector, static_cast<std::size_t>(vector.size) + 1);
        source = vector.buffer + index;
    }
    MoveConstructStop(vector.buffer + vector.size, *source);
    ++vector.size;
}

void SwapInlineBuffers(Stop* left, Stop* right, std::size_t leftSize, std::size_t rightSize) {
    if (left == right) return;
    if (leftSize > kLegacyGradientColorStopInlineCapacity || rightSize > kLegacyGradientColorStopInlineCapacity)
        throw std::invalid_argument("WTF::Vector<WebCore::Gradient::ColorStop>: inline buffer holds more elements than its capacity");
    const std::size_t swapBound = std::min(leftSize, rightSize);
    for (std::size_t i = 0; i < swapBound; ++i) SwapStops(left[i], right[i]);
    MoveStops(left + swapBound, left + leftSize, right + swapBound);
    MoveStops(right + swapBound, right + rightSize, left + swapBound);
}

void SwapVectors(StopVector& vector, StopVector& other) {
    const std::size_t mySize = vector.size;
    const std::size_t otherSize = other.size;
    if (vector.buffer == vector.InlineBuffer() && other.buffer == other.InlineBuffer()) {
        SwapInlineBuffers(vector.InlineBuffer(), other.InlineBuffer(), mySize, otherSize);
        std::swap(vector.capacity, other.capacity);
    } else if (vector.buffer == vector.InlineBuffer()) {
        vector.buffer = other.buffer;
        other.buffer = other.InlineBuffer();
        SwapInlineBuffers(vector.InlineBuffer(), other.InlineBuffer(), mySize, 0);
        std::swap(vector.capacity, other.capacity);
    } else if (other.buffer == other.InlineBuffer()) {
        other.buffer = vector.buffer;
        vector.buffer = vector.InlineBuffer();
        SwapInlineBuffers(vector.InlineBuffer(), other.InlineBuffer(), 0, otherSize);
        std::swap(vector.capacity, other.capacity);
    } else {
        std::swap(vector.buffer, other.buffer);
        std::swap(vector.capacity, other.capacity);
    }
    std::swap(vector.size, other.size);
}

void DestroyVector(StopVector& vector) {
    if (vector.size) {
        Stop* begin = Begin(vector);
        for (Stop* stop = begin; stop != begin + vector.size; ++stop) DestroyStop(*stop);
    }
    DeallocateBuffer(vector, vector.buffer);
}

std::size_t AlternativeSize(signed char index) {
    switch (index) {
    case kLegacyGradientLinearIndex:
        return sizeof(LegacyGradientLinearData);
    case kLegacyGradientRadialIndex:
        return sizeof(LegacyGradientRadialData);
    case kLegacyGradientConicIndex:
        return sizeof(LegacyGradientConicData);
    case kLegacyGradientValuelessIndex:
        return 0;
    default:
        throw std::invalid_argument("WebCore::Gradient::create: invalid WTF::Variant index");
    }
}

void Destroy(LegacyGradient& gradient) {
    DestroyVector(gradient.stops);
}

bool TransformsEqual(const WebCore::AffineTransform& a, const WebCore::AffineTransform& b) {
    for (std::size_t i = 0; i < a.m_transform.size(); ++i) {
        if (!(a.m_transform[i] == b.m_transform[i])) return false;
    }
    return true;
}

}


extern "C" {

LegacyGradientRef APS5_VABI _ZN7WebCore8Gradient6createEON3WTF7VariantIJNS0_10LinearDataENS0_10RadialDataENS0_9ConicDataEEEE(LegacyGradientData* data) {
    LegacyGradientData& source = Checked(data, "create", "WTF::Variant");
    const std::size_t alternativeSize = AlternativeSize(source.index);
    auto* gradient = static_cast<LegacyGradient*>(_ZN3WTF10fastMallocEm(sizeof(LegacyGradient)));
    new (gradient) LegacyGradient{};
    gradient->refCount = 1;
    std::memcpy(gradient->data.storage.data(), source.storage.data(), alternativeSize);
    gradient->data.index = source.index;
    gradient->stops.buffer = gradient->stops.InlineBuffer();
    gradient->stops.capacity = kLegacyGradientColorStopInlineCapacity;
    gradient->stops.size = 0;
    gradient->stopsSorted = false;
    gradient->spreadMethod = 0;
    gradient->cachedHash = 0;
    gradient->gradientSpaceTransformation = WebCore::AffineTransform{};
    return LegacyGradientRef(gradient);
}

void APS5_VABI _ZN7WebCore8Gradient12addColorStopEONS0_9ColorStopE(LegacyGradient* self, LegacyGradientColorStop* stop) {
    LegacyGradient& gradient = Checked(self, "addColorStop", "this");
    Append(gradient.stops, Checked(stop, "addColorStop", "ColorStop"));
    gradient.stopsSorted = false;
    gradient.cachedHash = 0;
}

void APS5_VABI _ZN7WebCore8Gradient19setSortedColorStopsEON3WTF6VectorINS0_9ColorStopELm2ENS1_15CrashOnOverflowELm16ENS1_10FastMallocEEE(LegacyGradient* self, LegacyGradientColorStopVector* stops) {
    LegacyGradient& gradient = Checked(self, "setSortedColorStops", "this");
    SwapVectors(gradient.stops, Checked(stops, "setSortedColorStops", "ColorStopVector"));
    gradient.stopsSorted = true;
    gradient.cachedHash = 0;
}

void APS5_VABI _ZN7WebCore8Gradient15setSpreadMethodENS_20GradientSpreadMethodE(LegacyGradient* self, std::uint8_t spreadMethod) {
    LegacyGradient& gradient = Checked(self, "setSpreadMethod", "this");
    if (gradient.spreadMethod == spreadMethod) return;
    gradient.spreadMethod = spreadMethod;
    gradient.cachedHash = 0;
}

void APS5_VABI _ZN7WebCore8Gradient25setGradientSpaceTransformERKNS_15AffineTransformE(LegacyGradient* self, const WebCore::AffineTransform* gradientSpaceTransformation) {
    LegacyGradient& gradient = Checked(self, "setGradientSpaceTransform", "this");
    const WebCore::AffineTransform transform = Checked(gradientSpaceTransformation, "setGradientSpaceTransform", "AffineTransform");
    if (TransformsEqual(gradient.gradientSpaceTransformation, transform)) return;
    gradient.gradientSpaceTransformation = transform;
    gradient.cachedHash = 0;
}

void APS5_VABI _ZN7WebCore8GradientD1Ev(LegacyGradient* self) {
    Destroy(Checked(self, "~Gradient", "this"));
}

void APS5_VABI _ZN7WebCore8GradientD2Ev(LegacyGradient* self) {
    Destroy(Checked(self, "~Gradient", "this"));
}

}
