// Derived from https://github.com/WebKit/WebKit/blob/c55364d53f971f63a709976f168d932d558b8909/Source/WebCore/platform/graphics/displaylists/DisplayListItems.h
// Derived from https://github.com/WebKit/WebKit/blob/c55364d53f971f63a709976f168d932d558b8909/Source/WebCore/platform/graphics/displaylists/DisplayListItems.cpp
/*
 * Copyright (C) 2015 Apple Inc. All rights reserved.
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

// Derived from https://github.com/WebKit/WebKit/blob/c55364d53f971f63a709976f168d932d558b8909/Source/WebCore/html/ImageData.h
/*
 * Copyright (C) 2008, 2009 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 * 3.  Neither the name of Apple Inc. ("Apple") nor the names of
 *     its contributors may be used to endorse or promote products derived
 *     from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE AND ITS CONTRIBUTORS "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

// Derived from https://github.com/WebKit/WebKit/blob/c55364d53f971f63a709976f168d932d558b8909/Source/WTF/wtf/RefCounted.h
/*
 * Copyright (C) 2006, 2007, 2008, 2009, 2010, 2013 Apple Inc. All rights reserved.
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

// Derived from https://github.com/WebKit/WebKit/blob/c55364d53f971f63a709976f168d932d558b8909/Source/WTF/wtf/Ref.h
/*
 * Copyright (C) 2013-2020 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "prx/libSceNKWebKit/include/DisplayListPutImageDataExports.hpp"
#include "prx/libc/include/General.hpp"

#include <stdexcept>
#include <string>

namespace {

using NKWebKit::DisplayListAbi::Bounds;
using NKWebKit::DisplayListAbi::ConstructDrawingItem;
using NKWebKit::DisplayListAbi::DefaultLocalBounds;
using NKWebKit::DisplayListAbi::DeleteItem;
using NKWebKit::DisplayListAbi::DestroyItem;
using NKWebKit::DisplayListAbi::DrawingItemVtable;
using NKWebKit::DisplayListAbi::IsDrawingItem;
using NKWebKit::DisplayListAbi::ItemType;
using NKWebKit::DisplayListAbi::OptionalFloatRect;
using NKWebKit::DisplayListPutImageDataAbi::AlphaPremultiplication;
using NKWebKit::DisplayListPutImageDataAbi::ImageData;
using NKWebKit::DisplayListPutImageDataAbi::PutImageData;

template<typename T> T& Checked(T* value, const char* function) {
    if (!value) throw std::invalid_argument(std::string(function) + " requires an object");
    return *value;
}

void APS5_VABI PutImageDataApply(const void*, void*) {}

OptionalFloatRect APS5_VABI PutImageDataGlobalBounds(const void* self) {
    const auto& item = Checked(static_cast<const PutImageData*>(self), "WebCore::DisplayList::PutImageData::globalBounds");
    return Bounds(WebCore::FloatRect{{static_cast<float>(item.destPoint.m_x), static_cast<float>(item.destPoint.m_y)},
        {static_cast<float>(item.srcRect.m_size.m_width), static_cast<float>(item.srcRect.m_size.m_height)}});
}

void APS5_VABI PutImageDataCompleteDestructor(void* self) {
    _ZN7WebCore11DisplayList12PutImageDataD1Ev(static_cast<PutImageData*>(self));
}

void APS5_VABI PutImageDataDeletingDestructor(void* self) {
    _ZN7WebCore11DisplayList12PutImageDataD0Ev(static_cast<PutImageData*>(self));
}

const DrawingItemVtable PutImageDataTable{
    {PutImageDataCompleteDestructor, PutImageDataDeletingDestructor, PutImageDataApply, IsDrawingItem},
    DefaultLocalBounds,
    PutImageDataGlobalBounds,
};

void ConstructPutImageData(PutImageData& self, AlphaPremultiplication inputFormat, ImageData** imageData, const WebCore::IntRect* srcRect, const WebCore::IntPoint* destPoint, AlphaPremultiplication destFormat) {
    if (!imageData || !*imageData || !srcRect || !destPoint)
        throw std::invalid_argument("WebCore::DisplayList::PutImageData::PutImageData requires image data, a source rectangle and a destination point");
    ConstructDrawingItem(self.drawingItem.item, self.drawingItem.extent, &PutImageDataTable, ItemType::PutImageData);
    self.srcRect = *srcRect;
    self.destPoint = *destPoint;
    self.imageData = *imageData;
    *imageData = nullptr;
    self.inputFormat = inputFormat;
    self.destFormat = destFormat;
}

void DestroyPutImageData(PutImageData& self, const char* function) {
    if (ImageData* imageData = self.imageData) {
        const std::uint32_t refCount = imageData->refCount - 1;
        if (!refCount) NotImplemented_nid_no_patch(function);
        imageData->refCount = refCount;
    }
    DestroyItem(self.drawingItem.item);
}

}

extern "C" {

void APS5_VABI _ZN7WebCore11DisplayList12PutImageDataC1ENS_22AlphaPremultiplicationEON3WTF3RefINS_9ImageDataENS3_13DumbPtrTraitsIS5_EEEERKNS_7IntRectERKNS_8IntPointES2_(PutImageData* self, AlphaPremultiplication inputFormat, ImageData** imageData, const WebCore::IntRect* srcRect, const WebCore::IntPoint* destPoint, AlphaPremultiplication destFormat) {
    ConstructPutImageData(Checked(self, "WebCore::DisplayList::PutImageData::PutImageData"), inputFormat, imageData, srcRect, destPoint, destFormat);
}

void APS5_VABI _ZN7WebCore11DisplayList12PutImageDataC2ENS_22AlphaPremultiplicationEON3WTF3RefINS_9ImageDataENS3_13DumbPtrTraitsIS5_EEEERKNS_7IntRectERKNS_8IntPointES2_(PutImageData* self, AlphaPremultiplication inputFormat, ImageData** imageData, const WebCore::IntRect* srcRect, const WebCore::IntPoint* destPoint, AlphaPremultiplication destFormat) {
    ConstructPutImageData(Checked(self, "WebCore::DisplayList::PutImageData::PutImageData"), inputFormat, imageData, srcRect, destPoint, destFormat);
}

void APS5_VABI _ZN7WebCore11DisplayList12PutImageDataC1ENS_22AlphaPremultiplicationERKNS_9ImageDataERKNS_7IntRectERKNS_8IntPointES2_(PutImageData*, AlphaPremultiplication, const ImageData*, const WebCore::IntRect*, const WebCore::IntPoint*, AlphaPremultiplication) {
    NotImplemented_nid_no_patch(__func__);
}

void APS5_VABI _ZN7WebCore11DisplayList12PutImageDataC2ENS_22AlphaPremultiplicationERKNS_9ImageDataERKNS_7IntRectERKNS_8IntPointES2_(PutImageData*, AlphaPremultiplication, const ImageData*, const WebCore::IntRect*, const WebCore::IntPoint*, AlphaPremultiplication) {
    NotImplemented_nid_no_patch(__func__);
}

void APS5_VABI _ZN7WebCore11DisplayList12PutImageDataD1Ev(PutImageData* self) {
    DestroyPutImageData(Checked(self, "WebCore::DisplayList::PutImageData::~PutImageData"), __func__);
}

void APS5_VABI _ZN7WebCore11DisplayList12PutImageDataD2Ev(PutImageData* self) {
    DestroyPutImageData(Checked(self, "WebCore::DisplayList::PutImageData::~PutImageData"), __func__);
}

void APS5_VABI _ZN7WebCore11DisplayList12PutImageDataD0Ev(PutImageData* self) {
    auto& item = Checked(self, "WebCore::DisplayList::PutImageData::~PutImageData");
    DestroyPutImageData(item, __func__);
    DeleteItem(&item);
}

}
