// Derived from https://github.com/neonmodder123/PS5-WebKit-11.x/blob/80f77e94c63ee7202eec3d4b5b1a021dd89011ba/Source/WebCore/platform/graphics/GraphicsLayerTransform.cpp
/*
 Copyright (C) 2011 Nokia Corporation and/or its subsidiary(-ies)

 This library is free software; you can redistribute it and/or
 modify it under the terms of the GNU Library General Public
 License as published by the Free Software Foundation; either
 version 2 of the License, or (at your option) any later version.

 This library is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 Library General Public License for more details.

 You should have received a copy of the GNU Library General Public License
 along with this library; see the file COPYING.LIB.  If not, write to
 the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 Boston, MA 02110-1301, USA.
 */

#include "prx/libc/include/general/VabiMacros.hpp"
#include "prx/libSceNKWebKit/include/GraphicsLayerTransformExports.hpp"

#include <stdexcept>

namespace {

using NKWebKit::WebCoreAbi::GraphicsLayerTransform;

void Construct(GraphicsLayerTransform* self) {
    if (!self) throw std::invalid_argument("WebCore::GraphicsLayerTransform::GraphicsLayerTransform: null this");
    self->m_anchorPoint = {0.5f, 0.5f, 0.0f};
    self->m_position = WebCore::FloatPoint{};
    self->m_size = WebCore::FloatSize{};
    self->m_flattening = true;
    self->m_dirty = false;
    self->m_childrenDirty = false;
    self->m_local = WebCore::TransformationMatrix{};
    self->m_children = WebCore::TransformationMatrix{};
    self->m_combined = WebCore::TransformationMatrix{};
    self->m_combinedForChildren = WebCore::TransformationMatrix{};
}

}  // namespace

extern "C" {

void APS5_VABI _ZN7WebCore22GraphicsLayerTransformC1Ev(GraphicsLayerTransform* self) {
    Construct(self);
}

void APS5_VABI _ZN7WebCore22GraphicsLayerTransformC2Ev(GraphicsLayerTransform* self) {
    Construct(self);
}

}
