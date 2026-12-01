// Derived from https://github.com/neonmodder123/PS5-WebKit-11.x/blob/80f77e94c63ee7202eec3d4b5b1a021dd89011ba/Source/JavaScriptCore/runtime/CachePayload.cpp#L31-L57
// Derived from https://github.com/neonmodder123/PS5-WebKit-11.x/blob/80f77e94c63ee7202eec3d4b5b1a021dd89011ba/Source/JavaScriptCore/runtime/CachePayload.h#L48-L50
/*
 * Copyright (C) 2019 Apple Inc. All rights reserved.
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

#include "prx/libSceNKWebKit/include/JscCachePayloadExports.hpp"
#include "prx/libSceNKWebKit/include/WtfExports.hpp"

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <utility>

namespace {

using NKWebKit::JscCachePayloadAbi::CachePayload;
using NKWebKit::JscCachePayloadAbi::MallocPayload;
using NKWebKit::JscCachePayloadAbi::MallocPtr;

constexpr std::uint32_t MappedIndex = 0;
constexpr std::uint32_t MallocIndex = 1;
constexpr std::uint32_t ValuelessIndex = 0xFFFFFFFF;

CachePayload& Checked(CachePayload* payload) {
    if (!payload) throw std::invalid_argument("null JSC::CachePayload");
    return *payload;
}

std::uint32_t Alternative(const CachePayload& payload) {
    const std::uint32_t index = payload.index;
    if (index != MappedIndex && index != MallocIndex && index != ValuelessIndex) throw std::invalid_argument("invalid JSC::CachePayload variant index");
    return index;
}

void FreeMallocPtr(std::uint8_t* pointer) {
    _ZN3WTF8fastFreeEPv(pointer);
}

void ConstructMapped(CachePayload& payload, WTF::MappedFileData& source) {
    void* data = std::exchange(source.data, nullptr);
    unsigned size = std::exchange(source.size, 0u);
    std::construct_at(&payload.mapped, WTF::MappedFileData{data, size});
    payload.index = MappedIndex;
}

void MoveAssignMallocPtr(MallocPtr& target, MallocPtr& source) {
    std::uint8_t* moved = source.pointer;
    source.pointer = nullptr;
    std::uint8_t* previous = target.pointer;
    target.pointer = moved;
    FreeMallocPtr(previous);
}

void Destroy(CachePayload& payload) {
    switch (Alternative(payload)) {
    case MappedIndex:
        _ZN3WTF14FileSystemImpl14MappedFileDataD1Ev(&payload.mapped);
        break;
    case MallocIndex:
        FreeMallocPtr(payload.allocation.data.pointer);
        break;
    }
    payload.index = ValuelessIndex;
}

void ConstructDefault(CachePayload& payload) {
    std::construct_at(&payload.mapped, WTF::MappedFileData{nullptr, 0});
    payload.index = MappedIndex;
}

void ConstructMalloc(CachePayload& payload, std::uint8_t* pointer, std::size_t size) {
    std::construct_at(&payload.allocation, MallocPayload{MallocPtr{pointer}, size});
    payload.index = MallocIndex;
}

void MoveAssign(CachePayload& target, CachePayload& source) {
    const std::uint32_t sourceIndex = Alternative(source);
    const std::uint32_t targetIndex = Alternative(target);
    if (sourceIndex == ValuelessIndex) {
        Destroy(target);
        return;
    }
    if (sourceIndex == targetIndex) {
        if (sourceIndex == MappedIndex) {
            ConstructMapped(target, source.mapped);
        } else {
            MoveAssignMallocPtr(target.allocation.data, source.allocation.data);
            target.allocation.size = source.allocation.size;
        }
        return;
    }
    Destroy(target);
    if (sourceIndex == MappedIndex) {
        ConstructMapped(target, source.mapped);
    } else {
        std::uint8_t* pointer = source.allocation.data.pointer;
        source.allocation.data.pointer = nullptr;
        ConstructMalloc(target, pointer, source.allocation.size);
    }
}

void AssignEmpty(CachePayload& payload) {
    if (Alternative(payload) == MallocIndex) {
        MallocPtr empty{nullptr};
        MoveAssignMallocPtr(payload.allocation.data, empty);
        payload.allocation.size = 0;
        return;
    }
    Destroy(payload);
    ConstructMalloc(payload, nullptr, 0);
}

}  // namespace

extern "C" {

CachePayload* APS5_VABI _ZN3JSC12CachePayload17makeMappedPayloadEON3WTF14FileSystemImpl14MappedFileDataE(CachePayload* result, WTF::MappedFileData* data) {
    CachePayload& payload = Checked(result);
    if (!data) throw std::invalid_argument("null WTF::FileSystemImpl::MappedFileData");
    ConstructMapped(payload, *data);
    return result;
}

CachePayload* APS5_VABI _ZN3JSC12CachePayload17makeMallocPayloadEON3WTF9MallocPtrIhNS1_10FastMallocEEEm(CachePayload* result, MallocPtr* data, std::size_t size) {
    CachePayload& payload = Checked(result);
    if (!data) throw std::invalid_argument("null WTF::MallocPtr");
    std::uint8_t* pointer = data->pointer;
    data->pointer = nullptr;
    ConstructMalloc(payload, pointer, size);
    return result;
}

CachePayload* APS5_VABI _ZN3JSC12CachePayload16makeEmptyPayloadEv(CachePayload* result) {
    ConstructMalloc(Checked(result), nullptr, 0);
    return result;
}

void APS5_VABI _ZN3JSC12CachePayloadC1EOS0_(CachePayload* self, CachePayload* other) {
    CachePayload& target = Checked(self);
    CachePayload& source = Checked(other);
    Alternative(source);
    ConstructDefault(target);
    MoveAssign(target, source);
    AssignEmpty(source);
}

void APS5_VABI _ZN3JSC12CachePayloadC2EOS0_(CachePayload* self, CachePayload* other) {
    _ZN3JSC12CachePayloadC1EOS0_(self, other);
}

void APS5_VABI _ZN3JSC12CachePayloadD1Ev(CachePayload* self) {
    Destroy(Checked(self));
}

}
