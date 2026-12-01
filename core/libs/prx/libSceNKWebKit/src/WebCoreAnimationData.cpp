// Derived from https://github.com/neonmodder123/PS5-WebKit-11.x/blob/80f77e94c63ee7202eec3d4b5b1a021dd89011ba/Source/WebCore/platform/animation/Animation.cpp
/*
 * Copyright (C) 1999 Antti Koivisto (koivisto@kde.org)
 * Copyright (C) 2004-2017 Apple Inc. All rights reserved.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 *
 */

#include "prx/libc/include/General.hpp"
#include "prx/libc/include/general/VabiMacros.hpp"
#include "prx/libSceNKWebKit/include/WebCoreAnimationDataExports.hpp"

#include <stdexcept>
#include <utility>

namespace {

using NKWebKit::WebCoreAbi::Animation;
using NKWebKit::WebCoreAbi::AnimatablePropertyIndex;
using NKWebKit::WebCoreAbi::TimingFunction;
using NKWebKit::WtfAbi::StringImpl;

constexpr unsigned kStringRefCountIncrement = 2;
constexpr unsigned kStringKindMask = 48;
constexpr unsigned kStringBufferOwnershipMask = 3;
constexpr unsigned kStringBufferExternal = 3;

bool StringReleaseIsModelled(const StringImpl* impl) {
    if (!impl || impl->refCount != kStringRefCountIncrement) return true;
    return !(impl->hashAndFlags & kStringKindMask) && (impl->hashAndFlags & kStringBufferOwnershipMask) != kStringBufferExternal;
}

void CheckTimingFunction(const TimingFunction* function) {
    if (!function || function->refCount != 1) return;
    if (!function->vptr) throw std::invalid_argument("WebCore::Animation::~Animation: WebCore::TimingFunction without a vtable");
    if (!function->vptr->deletingDestructor) throw std::invalid_argument("WebCore::Animation::~Animation: WebCore::TimingFunction without a deleting destructor");
}

void Deref(TimingFunction* function) {
    if (!function) return;
    const unsigned remaining = function->refCount - 1;
    if (!remaining) {
        function->vptr->deletingDestructor(function);
        return;
    }
    function->refCount = remaining;
}

AnimatablePropertyIndex PropertyIndex(const Animation& animation) {
    const auto index = static_cast<AnimatablePropertyIndex>(animation.property.animatableProperty.index);
    switch (index) {
    case AnimatablePropertyIndex::CSSPropertyID:
    case AnimatablePropertyIndex::AtomString:
    case AnimatablePropertyIndex::Valueless:
        return index;
    }
    throw std::invalid_argument("WebCore::Animation::~Animation: invalid std::variant index in WebCore::Animation::TransitionProperty");
}

void Destroy(Animation* self) {
    if (!self) throw std::invalid_argument("WebCore::Animation::~Animation: null this");
    const bool ownsAtom = PropertyIndex(*self) == AnimatablePropertyIndex::AtomString;
    CheckTimingFunction(self->defaultTimingFunctionForKeyframes);
    CheckTimingFunction(self->timingFunction);
    if (!StringReleaseIsModelled(self->name.string)) NotImplemented_nid_no_patch(__func__);
    if (ownsAtom && !StringReleaseIsModelled(self->property.animatableProperty.atom)) NotImplemented_nid_no_patch(__func__);
    Deref(std::exchange(self->defaultTimingFunctionForKeyframes, nullptr));
    Deref(std::exchange(self->timingFunction, nullptr));
    NKWebKit::WtfAbi::Release(std::exchange(self->name.string, nullptr));
    if (ownsAtom) NKWebKit::WtfAbi::Release(std::exchange(self->property.animatableProperty.atom, nullptr));
}

}  // namespace

extern "C" {

void APS5_VABI _ZN7WebCore9AnimationC1Ev(Animation*) {
    NotImplemented_nid_no_patch(__func__);
}

void APS5_VABI _ZN7WebCore9AnimationC2Ev(Animation*) {
    NotImplemented_nid_no_patch(__func__);
}

void APS5_VABI _ZN7WebCore9AnimationD1Ev(Animation* self) {
    Destroy(self);
}

void APS5_VABI _ZN7WebCore9AnimationD2Ev(Animation* self) {
    Destroy(self);
}

}
