// Derived from https://github.com/WebKit/WebKit/blob/c55364d53f971f63a709976f168d932d558b8909/Source/WTF/wtf/HashTable.h
/*
 * Copyright (C) 2005-2019 Apple Inc. All rights reserved.
 * Copyright (C) 2008 David Levin <levin@chromium.org>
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

// Derived from https://github.com/neonmodder123/PS5-WebKit-11.x/blob/80f77e94c63ee7202eec3d4b5b1a021dd89011ba/Source/WTF/wtf/HashTable.h
/*
 * Copyright (C) 2005-2022 Apple Inc. All rights reserved.
 * Copyright (C) 2008 David Levin <levin@chromium.org>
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

// Derived from https://github.com/WebKit/WebKit/blob/c55364d53f971f63a709976f168d932d558b8909/Source/WTF/wtf/text/StringHasher.h
/*
 * Copyright (C) 2005-2017 Apple Inc. All rights reserved.
 * Copyright (C) 2010 Patrick Gansterer <paroga@paroga.com>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 *
 */

// Derived from https://github.com/WebKit/WebKit/blob/c55364d53f971f63a709976f168d932d558b8909/Source/WTF/wtf/text/StringHash.h
/*
 * Copyright (C) 2006-2019 Apple Inc. All rights reserved
 * Copyright (C) Research In Motion Limited 2009. All rights reserved.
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
#include "prx/libSceNKWebKit/include/WtfExports.hpp"
#include "prx/libSceNKWebKit/src/WtfStringHashSetAbi.hpp"

#include <cstddef>
#include <cstdint>
#include <new>
#include <stdexcept>

namespace NKWebKit::WtfAbi {

namespace {

constexpr unsigned StringHashingStartValue = 0x9E3779B9U;
constexpr unsigned StringHasherFlagCount = 8;
constexpr unsigned StringHasherMaskHash = (1U << (32 - StringHasherFlagCount)) - 1;
constexpr unsigned StringImplFlag8BitBuffer = 1U << 2;

unsigned* Metadata(StringImpl** table) {
    return reinterpret_cast<unsigned*>(table);
}

const unsigned* Metadata(StringImpl* const* table) {
    return reinterpret_cast<const unsigned*>(table);
}

char16_t ToASCIILower(char16_t character) {
    return static_cast<char16_t>(character | ((character >= u'A' && character <= u'Z') << 5));
}

const StringImpl& CheckedKey(const StringImpl* key) {
    if (!key) throw std::invalid_argument("WTF::HashSet<String, ASCIICaseInsensitiveHash>: null key");
    if (key == StringHashSetDeletedBucket())
        throw std::invalid_argument("WTF::HashSet<String, ASCIICaseInsensitiveHash>: deleted-value key");
    if (key->length && !key->data)
        throw std::invalid_argument("WTF::HashSet<String, ASCIICaseInsensitiveHash>: key without characters");
    return *key;
}

char16_t FoldedCharacter(const StringImpl& string, unsigned index) {
    if (string.hashAndFlags & StringImplFlag8BitBuffer)
        return ToASCIILower(static_cast<const unsigned char*>(string.data)[index]);
    return ToASCIILower(static_cast<const char16_t*>(string.data)[index]);
}

unsigned DoubleHash(unsigned key) {
    key = ~key + (key >> 23);
    key ^= (key << 12);
    key ^= (key >> 7);
    key ^= (key << 2);
    key ^= (key >> 20);
    return key;
}

class Prober {
public:
    Prober(unsigned hash, unsigned sizeMask, HashTableProbe probe)
        : m_hash(hash), m_sizeMask(sizeMask), m_index(hash & sizeMask), m_probe(probe) {}

    unsigned index() const { return m_index; }

    void advance() {
        if (m_probe == HashTableProbe::DoubleHash) {
            if (!m_step) m_step = 1 | DoubleHash(m_hash);
            m_index = (m_index + m_step) & m_sizeMask;
            return;
        }
        ++m_step;
        m_index = (m_index + m_step) & m_sizeMask;
    }

private:
    unsigned m_hash;
    unsigned m_sizeMask;
    unsigned m_index;
    HashTableProbe m_probe;
    unsigned m_step{0};
};

bool IsEmptyBucket(const StringImpl* bucket) {
    return !bucket;
}

bool IsDeletedBucket(const StringImpl* bucket) {
    return bucket == StringHashSetDeletedBucket();
}

bool ShouldExpand(std::uint64_t keyAndDeleteCount, std::uint64_t tableSize) {
    if (tableSize <= StringHashSetMaxSmallTableCapacity) return keyAndDeleteCount * 4 >= tableSize * 3;
    return keyAndDeleteCount * 2 >= tableSize;
}

StringImpl** AllocateTable(unsigned size) {
    void* storage = _ZN3WTF16fastZeroedMallocEm(StringHashSetMetadataSize + std::size_t(size) * sizeof(StringImpl*));
    if (!storage) throw std::bad_alloc();
    return reinterpret_cast<StringImpl**>(static_cast<char*>(storage) + StringHashSetMetadataSize);
}

StringImpl** LookupForReinsert(StringImpl** table, const StringImpl* key, HashTableProbe probe) {
    Prober prober(ASCIICaseInsensitiveStringHash(key), Metadata(table)[StringHashSetTableSizeMaskOffset], probe);
    while (!IsEmptyBucket(table[prober.index()])) prober.advance();
    return table + prober.index();
}

StringImpl** Rehash(ASCIICaseInsensitiveStringHashSet& set, unsigned newTableSize, StringImpl** entry, HashTableProbe probe) {
    StringImpl** oldTable = set.table;
    const unsigned oldTableSize = StringHashSetTableSize(set);
    const unsigned oldKeyCount = StringHashSetKeyCount(set);
    StringImpl** newTable = AllocateTable(newTableSize);
    unsigned* metadata = Metadata(newTable);
    metadata[StringHashSetTableSizeOffset] = newTableSize;
    metadata[StringHashSetTableSizeMaskOffset] = newTableSize - 1;
    metadata[StringHashSetDeletedCountOffset] = 0;
    metadata[StringHashSetKeyCountOffset] = oldKeyCount;
    StringImpl** newEntry = nullptr;
    for (unsigned i = 0; i != oldTableSize; ++i) {
        StringImpl* oldEntry = oldTable[i];
        if (IsDeletedBucket(oldEntry) || IsEmptyBucket(oldEntry)) continue;
        StringImpl** reinserted = LookupForReinsert(newTable, oldEntry, probe);
        *reinserted = oldEntry;
        if (oldTable + i == entry) newEntry = reinserted;
    }
    set.table = newTable;
    if (oldTable) _ZN3WTF8fastFreeEPv(reinterpret_cast<char*>(oldTable) - StringHashSetMetadataSize);
    return newEntry;
}

StringImpl** Expand(ASCIICaseInsensitiveStringHashSet& set, StringImpl** entry, HashTableProbe probe) {
    const unsigned oldSize = StringHashSetTableSize(set);
    unsigned newSize;
    if (!oldSize)
        newSize = StringHashSetMinimumTableSize;
    else if (StringHashSetKeyCount(set) * StringHashSetMinLoad < oldSize * 2)
        newSize = oldSize;
    else
        newSize = oldSize * 2;
    return Rehash(set, newSize, entry, probe);
}

}  // namespace

StringImpl* StringHashSetDeletedBucket() {
    return reinterpret_cast<StringImpl*>(~std::uintptr_t{0});
}

unsigned ASCIICaseInsensitiveStringHash(const StringImpl* key) {
    const StringImpl& string = CheckedKey(key);
    unsigned result = StringHashingStartValue;
    const unsigned pairs = string.length >> 1;
    for (unsigned pair = 0; pair < pairs; ++pair) {
        result += FoldedCharacter(string, pair * 2);
        result = (result << 16) ^ ((static_cast<unsigned>(FoldedCharacter(string, pair * 2 + 1)) << 11) ^ result);
        result += result >> 11;
    }
    if (string.length & 1) {
        result += FoldedCharacter(string, string.length - 1);
        result ^= result << 11;
        result += result >> 17;
    }
    result ^= result << 3;
    result += result >> 5;
    result ^= result << 2;
    result += result >> 15;
    result ^= result << 10;
    result &= StringHasherMaskHash;
    return result ? result : 0x80000000U >> StringHasherFlagCount;
}

bool EqualIgnoringASCIICase(const StringImpl* a, const StringImpl* b) {
    const StringImpl& first = CheckedKey(a);
    const StringImpl& second = CheckedKey(b);
    if (&first == &second) return true;
    if (first.length != second.length) return false;
    for (unsigned i = 0; i < first.length; ++i) {
        if (FoldedCharacter(first, i) != FoldedCharacter(second, i)) return false;
    }
    return true;
}

unsigned StringHashSetTableSize(const ASCIICaseInsensitiveStringHashSet& set) {
    return set.table ? Metadata(set.table)[StringHashSetTableSizeOffset] : 0U;
}

unsigned StringHashSetTableSizeMask(const ASCIICaseInsensitiveStringHashSet& set) {
    return set.table ? Metadata(set.table)[StringHashSetTableSizeMaskOffset] : 0U;
}

unsigned StringHashSetKeyCount(const ASCIICaseInsensitiveStringHashSet& set) {
    return set.table ? Metadata(set.table)[StringHashSetKeyCountOffset] : 0U;
}

unsigned StringHashSetDeletedCount(const ASCIICaseInsensitiveStringHashSet& set) {
    return set.table ? Metadata(set.table)[StringHashSetDeletedCountOffset] : 0U;
}

StringImpl* const* StringHashSetFind(const ASCIICaseInsensitiveStringHashSet& set, const StringImpl* key, HashTableProbe probe) {
    const unsigned hash = ASCIICaseInsensitiveStringHash(key);
    StringImpl* const* table = set.table;
    if (!table) return nullptr;
    Prober prober(hash, Metadata(table)[StringHashSetTableSizeMaskOffset], probe);
    while (true) {
        StringImpl* const* entry = table + prober.index();
        if (IsEmptyBucket(*entry)) return nullptr;
        if (!IsDeletedBucket(*entry) && EqualIgnoringASCIICase(*entry, key)) return entry;
        prober.advance();
    }
}

bool StringHashSetAdd(ASCIICaseInsensitiveStringHashSet& set, StringImpl* key, HashTableProbe probe) {
    const unsigned hash = ASCIICaseInsensitiveStringHash(key);
    if (!set.table) Expand(set, nullptr, probe);
    StringImpl** table = set.table;
    Prober prober(hash, Metadata(table)[StringHashSetTableSizeMaskOffset], probe);
    StringImpl** deletedEntry = nullptr;
    StringImpl** entry;
    while (true) {
        entry = table + prober.index();
        if (IsEmptyBucket(*entry)) break;
        if (IsDeletedBucket(*entry))
            deletedEntry = entry;
        else if (EqualIgnoringASCIICase(*entry, key))
            return false;
        prober.advance();
    }
    unsigned* metadata = Metadata(table);
    if (deletedEntry) {
        *deletedEntry = nullptr;
        entry = deletedEntry;
        metadata[StringHashSetDeletedCountOffset] -= 1U;
    }
    key->refCount += 2;
    *entry = key;
    metadata[StringHashSetKeyCountOffset] += 1U;
    if (ShouldExpand(std::uint64_t(metadata[StringHashSetKeyCountOffset]) + metadata[StringHashSetDeletedCountOffset],
            metadata[StringHashSetTableSizeOffset]))
        Expand(set, entry, probe);
    return true;
}

}  // namespace NKWebKit::WtfAbi
