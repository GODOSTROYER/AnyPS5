// Derived from https://github.com/WebKit/WebKit/blob/c55364d53f971f63a709976f168d932d558b8909/Source/WebCore/platform/graphics/GraphicsLayer.cpp
/*
 * Copyright (C) 2009 Apple Inc. All rights reserved.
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

// Derived from https://github.com/WebKit/WebKit/blob/c55364d53f971f63a709976f168d932d558b8909/Source/WTF/wtf/Vector.h
/*
 *  Copyright (C) 2005-2020 Apple Inc. All rights reserved.
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Library General Public
 *  License as published by the Free Software Foundation; either
 *  version 2 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Library General Public License for more details.
 *
 *  You should have received a copy of the GNU Library General Public License
 *  along with this library; see the file COPYING.LIB.  If not, write to
 *  the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 *  Boston, MA 02110-1301, USA.
 *
 */

#include "prx/libc/include/general/VabiMacros.hpp"
#include "prx/libSceNKWebKit/include/KeyframeValueListExports.hpp"
#include "prx/libSceNKWebKit/include/WtfExports.hpp"

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <utility>

namespace {

using NKWebKit::WebCoreAbi::AnimationValue;
using NKWebKit::WebCoreAbi::KeyframeValueList;
using Values = NKWebKit::WtfAbi::Vector<const AnimationValue*>;

constexpr std::size_t kMinCapacity = 16;

void ExpandCapacity(Values& values, std::size_t newMinCapacity) {
    const std::size_t capacity = values.capacity;
    const std::size_t newCapacity = std::max(newMinCapacity, std::max(kMinCapacity, capacity + capacity / 4 + 1));
    if (newCapacity <= capacity) return;
    if (newCapacity > std::numeric_limits<unsigned>::max() / sizeof(const AnimationValue*))
        throw std::length_error("WebCore::KeyframeValueList::insert: WTF::Vector capacity overflow");
    const AnimationValue** oldBuffer = values.buffer;
    auto** newBuffer = static_cast<const AnimationValue**>(_ZN3WTF10fastMallocEm(newCapacity * sizeof(const AnimationValue*)));
    if (values.size) std::memcpy(newBuffer, oldBuffer, values.size * sizeof(const AnimationValue*));
    values.buffer = newBuffer;
    values.capacity = static_cast<unsigned>(newCapacity);
    if (oldBuffer) _ZN3WTF8fastFreeEPv(oldBuffer);
}

double KeyTime(const AnimationValue* value) {
    if (!value) throw std::invalid_argument("WebCore::KeyframeValueList::insert: null WebCore::AnimationValue");
    return value->keyTime;
}

void Insert(KeyframeValueList* self, const AnimationValue** value) {
    if (!self) throw std::invalid_argument("WebCore::KeyframeValueList::insert: null this");
    if (!value) throw std::invalid_argument("WebCore::KeyframeValueList::insert: null std::unique_ptr<const WebCore::AnimationValue>");
    Values& values = self->values;
    if (values.size && !values.buffer) throw std::invalid_argument("WebCore::KeyframeValueList::insert: null WTF::Vector buffer");
    if (values.size > values.capacity) throw std::invalid_argument("WebCore::KeyframeValueList::insert: WTF::Vector size exceeds capacity");
    std::size_t position = values.size;
    for (std::size_t i = 0; i < values.size; ++i) {
        const double current = KeyTime(values.buffer[i]);
        const double inserted = KeyTime(*value);
        if (current == inserted) {
            position = i + 1;
            break;
        }
        if (current > inserted) {
            position = i;
            break;
        }
    }
    if (values.size == values.capacity) ExpandCapacity(values, static_cast<std::size_t>(values.size) + 1);
    const AnimationValue** spot = values.buffer + position;
    std::memmove(spot + 1, spot, (values.size - position) * sizeof(const AnimationValue*));
    *spot = std::exchange(*value, nullptr);
    ++values.size;
}

}  // namespace

extern "C" {

void APS5_VABI _ZN7WebCore17KeyframeValueList6insertESt10unique_ptrIKNS_14AnimationValueESt14default_deleteIS3_EE(
    KeyframeValueList* self, const AnimationValue** value) {
    Insert(self, value);
}

}
