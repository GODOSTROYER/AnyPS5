// Derived from https://github.com/WebKit/WebKit/blob/c55364d53f971f63a709976f168d932d558b8909/Source/WebCore/platform/Pasteboard.h
/*
 * Copyright (C) 2006-2018 Apple Inc. All rights reserved.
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

// Derived from https://github.com/WebKit/WebKit/blob/c55364d53f971f63a709976f168d932d558b8909/Source/WebCore/platform/Pasteboard.cpp
/*
 * Copyright (C) 2017 Apple Inc. All rights reserved.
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

// Derived from https://github.com/WebKit/WebKit/blob/c55364d53f971f63a709976f168d932d558b8909/Source/WTF/wtf/ThreadSafeRefCounted.h
/*
 * Copyright (C) 2007, 2008, 2010, 2013, 2014 Apple Inc. All rights reserved.
 * Copyright (C) 2007 Justin Haygood (jhaygood@reaktix.com)
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON
 * ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "prx/libSceNKWebKit/include/PasteboardImageExports.hpp"
#include "prx/libSceNKWebKit/include/WtfExports.hpp"
#include "prx/libc/include/General.hpp"

#include <atomic>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using NKWebKit::WebCoreAbi::LegacyImage;
using NKWebKit::WebCoreAbi::LegacyImageDeletingDestructorSlot;
using NKWebKit::WebCoreAbi::LegacyPasteboardImage;
using NKWebKit::WebCoreAbi::LegacySharedBuffer;
using NKWebKit::WebCoreAbi::LegacyVector;
using NKWebKit::WtfAbi::StringImpl;

using ImageDeletingDestructor = void (APS5_VABI*)(LegacyImage* self);

LegacyPasteboardImage& Checked(LegacyPasteboardImage* self, const char* operation) {
    if (!self) throw std::invalid_argument(std::string("WebCore::PasteboardImage::") + operation + ": null this");
    return *self;
}

template <typename T>
void CheckVector(const LegacyVector<T>& vector, const char* member) {
    if (vector.size > vector.capacity || (vector.capacity && !vector.buffer))
        throw std::invalid_argument(std::string("WebCore::PasteboardImage::~PasteboardImage: inconsistent ") + member + " vector");
}

unsigned Occurrences(const LegacyPasteboardImage& image, const LegacySharedBuffer* buffer) {
    unsigned count = image.resourceData == buffer;
    for (unsigned i = 0; i < image.clientData.size; ++i) count += image.clientData.buffer[i] == buffer;
    return count;
}

void CheckSharedBuffer(const LegacyPasteboardImage& image, LegacySharedBuffer* buffer) {
    if (!buffer) return;
    const unsigned refCount = std::atomic_ref<unsigned>(buffer->refCount).load();
    if (!refCount)
        throw std::invalid_argument("WebCore::PasteboardImage::~PasteboardImage: SharedBuffer with a zero reference count");
    if (refCount <= Occurrences(image, buffer)) NotImplemented_nid_no_patch("WebCore::SharedBuffer::~SharedBuffer");
}

ImageDeletingDestructor CheckImage(const LegacyImage* image) {
    if (!image) return nullptr;
    if (!image->refCount)
        throw std::invalid_argument("WebCore::PasteboardImage::~PasteboardImage: Image with a zero reference count");
    if (image->refCount != 1) return nullptr;
    if (!image->vtable) throw std::invalid_argument("WebCore::PasteboardImage::~PasteboardImage: Image vtable is null");
    const void* entry = image->vtable[LegacyImageDeletingDestructorSlot];
    if (!entry) throw std::invalid_argument("WebCore::PasteboardImage::~PasteboardImage: Image deleting destructor slot is null");
    return reinterpret_cast<ImageDeletingDestructor>(const_cast<void*>(entry));
}

void ReleaseSharedBuffer(LegacyPasteboardImage& image, LegacySharedBuffer* buffer) {
    if (!buffer) return;
    const unsigned releases = Occurrences(image, buffer);
    std::atomic_ref<unsigned> refCount(buffer->refCount);
    unsigned expected = refCount.load();
    do {
        if (expected <= releases) NotImplemented_nid_no_patch("WebCore::SharedBuffer::~SharedBuffer");
    } while (!refCount.compare_exchange_weak(expected, expected - releases));
    if (image.resourceData == buffer) image.resourceData = nullptr;
    for (unsigned i = 0; i < image.clientData.size; ++i) {
        if (image.clientData.buffer[i] == buffer) image.clientData.buffer[i] = nullptr;
    }
}

void ReleaseSharedBuffers(LegacyPasteboardImage& image) {
    ReleaseSharedBuffer(image, image.resourceData);
    for (unsigned i = 0; i < image.clientData.size; ++i) ReleaseSharedBuffer(image, image.clientData.buffer[i]);
}

std::vector<StringImpl*> Strings(const LegacyPasteboardImage& image) {
    std::vector<StringImpl*> strings{image.suggestedName, image.resourceMIMEType, image.url.title, image.url.url.impl};
    strings.insert(strings.end(), image.clientTypes.buffer, image.clientTypes.buffer + image.clientTypes.size);
    return strings;
}

void Construct(LegacyPasteboardImage* self) {
    LegacyPasteboardImage& image = Checked(self, "PasteboardImage");
    image.image = nullptr;
    image.url.url.impl = nullptr;
    _ZN3WTF3URL10invalidateEv(&image.url.url);
    image.url.title = nullptr;
    image.resourceData = nullptr;
    image.resourceMIMEType = nullptr;
    image.clientTypes = {nullptr, 0, 0};
    image.clientData = {nullptr, 0, 0};
    image.suggestedName = nullptr;
    image.imageSize = {};
}

void Destroy(LegacyPasteboardImage* self) {
    LegacyPasteboardImage& image = Checked(self, "~PasteboardImage");
    CheckVector(image.clientTypes, "clientTypes");
    CheckVector(image.clientData, "clientData");
    CheckSharedBuffer(image, image.resourceData);
    for (unsigned i = 0; i < image.clientData.size; ++i) CheckSharedBuffer(image, image.clientData.buffer[i]);
    const ImageDeletingDestructor deleteImage = CheckImage(image.image);
    if (!NKWebKit::WtfAbi::ReleasesAreModelled(Strings(image), "WebCore::PasteboardImage::~PasteboardImage"))
        NotImplemented_nid_no_patch("WTF::StringImpl::~StringImpl");

    ReleaseSharedBuffers(image);
    NKWebKit::WtfAbi::Release(image.suggestedName);
    if (image.clientData.buffer) _ZN3WTF8fastFreeEPv(image.clientData.buffer);
    for (unsigned i = 0; i < image.clientTypes.size; ++i) NKWebKit::WtfAbi::Release(image.clientTypes.buffer[i]);
    if (image.clientTypes.buffer) _ZN3WTF8fastFreeEPv(image.clientTypes.buffer);
    NKWebKit::WtfAbi::Release(image.resourceMIMEType);
    NKWebKit::WtfAbi::Release(image.url.title);
    NKWebKit::WtfAbi::Release(image.url.url.impl);
    if (deleteImage)
        deleteImage(image.image);
    else if (image.image)
        image.image->refCount -= 1;
}

}  // namespace

extern "C" {

void APS5_VABI _ZN7WebCore15PasteboardImageC1Ev(LegacyPasteboardImage* self) {
    Construct(self);
}

void APS5_VABI _ZN7WebCore15PasteboardImageC2Ev(LegacyPasteboardImage* self) {
    Construct(self);
}

void APS5_VABI _ZN7WebCore15PasteboardImageD1Ev(LegacyPasteboardImage* self) {
    Destroy(self);
}

void APS5_VABI _ZN7WebCore15PasteboardImageD2Ev(LegacyPasteboardImage* self) {
    Destroy(self);
}

}
