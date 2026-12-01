// Derived from https://github.com/WebKit/WebKit/blob/c55364d53f971f63a709976f168d932d558b8909/Source/WebCore/platform/MIMETypeRegistry.cpp
/*
 * Copyright (C) 2006-2019 Apple Inc. All rights reserved.
 * Copyright (C) 2008, 2009 Torch Mobile Inc. All rights reserved. (http://www.torchmobile.com/)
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

// Derived from https://github.com/neonmodder123/PS5-WebKit-11.x/blob/80f77e94c63ee7202eec3d4b5b1a021dd89011ba/Source/WebCore/platform/MIMETypeRegistry.cpp
/*
 * Copyright (C) 2006-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2008, 2009 Torch Mobile Inc. All rights reserved. (http://www.torchmobile.com/)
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

#include "prx/libSceNKWebKit/include/MimeTypeListsExports.hpp"
#include "prx/libSceNKWebKit/include/WtfExports.hpp"

#include <array>
#include <cstddef>
#include <cstring>

namespace {

using NKWebKit::WtfAbi::ASCIICaseInsensitiveStringHashSet;
using NKWebKit::WtfAbi::HashTableProbe;
using NKWebKit::WtfAbi::StringImpl;

constexpr unsigned StaticStringRefCount = 1;
constexpr unsigned StaticStringFlags = 12;

StringImpl StaticString(const char* characters) {
    StringImpl value{StaticStringRefCount, static_cast<unsigned>(std::strlen(characters)), characters, StaticStringFlags};
    _ZNK3WTF10StringImpl12hashSlowCaseEv(&value);
    return value;
}

template <std::size_t Count>
ASCIICaseInsensitiveStringHashSet BuildSet(std::array<StringImpl, Count>& keys, HashTableProbe probe) {
    ASCIICaseInsensitiveStringHashSet set{nullptr};
    for (StringImpl& key : keys) NKWebKit::WtfAbi::StringHashSetAdd(set, &key, probe);
    return set;
}

}  // namespace

extern "C" {

const ASCIICaseInsensitiveStringHashSet& APS5_VABI _ZN7WebCore16MIMETypeRegistry22systemPreviewMIMETypesEv() {
    static std::array<StringImpl, 4> keys{
        StaticString("model/vnd.usdz+zip"),
        StaticString("model/usd"),
        StaticString("model/vnd.pixar.usd"),
        StaticString("model/vnd.reality"),
    };
    static const ASCIICaseInsensitiveStringHashSet set = BuildSet(keys, HashTableProbe::DoubleHash);
    return set;
}

ASCIICaseInsensitiveStringHashSet& APS5_VABI _ZN7WebCore16MIMETypeRegistry26supportedNonImageMIMETypesEv() {
    static std::array<StringImpl, 29> keys{
        StaticString("text/html"),
        StaticString("text/xml"),
        StaticString("text/xsl"),
        StaticString("text/plain"),
        StaticString("text/"),
        StaticString("application/xml"),
        StaticString("application/xhtml+xml"),
        StaticString("application/vnd.wap.xhtml+xml"),
        StaticString("application/rss+xml"),
        StaticString("application/atom+xml"),
        StaticString("application/json"),
        StaticString("image/svg+xml"),
        StaticString("multipart/x-mixed-replace"),
        StaticString("application/ecmascript"),
        StaticString("application/javascript"),
        StaticString("application/x-ecmascript"),
        StaticString("application/x-javascript"),
        StaticString("text/ecmascript"),
        StaticString("text/javascript"),
        StaticString("text/javascript1.0"),
        StaticString("text/javascript1.1"),
        StaticString("text/javascript1.2"),
        StaticString("text/javascript1.3"),
        StaticString("text/javascript1.4"),
        StaticString("text/javascript1.5"),
        StaticString("text/jscript"),
        StaticString("text/livescript"),
        StaticString("text/x-ecmascript"),
        StaticString("text/x-javascript"),
    };
    static ASCIICaseInsensitiveStringHashSet set = BuildSet(keys, HashTableProbe::Quadratic);
    return set;
}

}
