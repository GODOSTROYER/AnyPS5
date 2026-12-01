// Derived from https://github.com/neonmodder123/PS5-WebKit-11.x/blob/80f77e94c63ee7202eec3d4b5b1a021dd89011ba/Source/WebCore/rendering/HitTestLocation.cpp
/*
 * Copyright (C) 2006, 2008, 2011, 2020 Apple Inc. All rights reserved.
 * Copyright (C) 2012 Nokia Corporation and/or its subsidiary(-ies)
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

#include "prx/libc/include/general/VabiMacros.hpp"
#include "prx/libSceNKWebKit/include/HitTestLocationLifetimeExports.hpp"

#include <cstddef>
#include <cstring>
#include <stdexcept>

namespace {

using NKWebKit::WebCoreAbi::LegacyHitTestLocation;

constexpr std::size_t kMemberBytes = offsetof(LegacyHitTestLocation, isRectilinear) + sizeof(bool);

static_assert(kMemberBytes == 66);

LegacyHitTestLocation& Checked(LegacyHitTestLocation* self) {
    if (!self) throw std::invalid_argument("WebCore::HitTestLocation::HitTestLocation: null this");
    return *self;
}

void ConstructDefault(LegacyHitTestLocation* self) {
    LegacyHitTestLocation& location = Checked(self);
    location.point = WebCore::LayoutPoint{};
    location.boundingBox = WebCore::IntRect{};
    location.transformedPoint = WebCore::FloatPoint{};
    location.transformedRect = WebCore::FloatQuad{};
    location.isRectBased = false;
    location.isRectilinear = true;
}

void ConstructCopy(LegacyHitTestLocation* self, const LegacyHitTestLocation* other) {
    LegacyHitTestLocation& location = Checked(self);
    if (!other) throw std::invalid_argument("WebCore::HitTestLocation::HitTestLocation: null WebCore::HitTestLocation");
    std::memmove(static_cast<void*>(&location), static_cast<const void*>(other), kMemberBytes);
}

}  // namespace

extern "C" {

void APS5_VABI _ZN7WebCore15HitTestLocationC1Ev(LegacyHitTestLocation* self) {
    ConstructDefault(self);
}

void APS5_VABI _ZN7WebCore15HitTestLocationC2Ev(LegacyHitTestLocation* self) {
    ConstructDefault(self);
}

void APS5_VABI _ZN7WebCore15HitTestLocationC1ERKS0_(LegacyHitTestLocation* self, const LegacyHitTestLocation* other) {
    ConstructCopy(self, other);
}

void APS5_VABI _ZN7WebCore15HitTestLocationC2ERKS0_(LegacyHitTestLocation* self, const LegacyHitTestLocation* other) {
    ConstructCopy(self, other);
}

}
