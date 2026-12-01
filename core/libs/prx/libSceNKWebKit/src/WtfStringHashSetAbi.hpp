#pragma once

#include "prx/libSceNKWebKit/src/WtfStringAbi.hpp"

#include <cstddef>
#include <type_traits>

namespace NKWebKit::WtfAbi {

struct ASCIICaseInsensitiveStringHashSet {
    StringImpl** table;
};

enum class HashTableProbe {
    DoubleHash,
    Quadratic,
};

inline constexpr std::size_t StringHashSetMetadataSize = 4 * sizeof(unsigned);
inline constexpr unsigned StringHashSetMinimumTableSize = 8;
inline constexpr unsigned StringHashSetMinLoad = 6;
inline constexpr unsigned StringHashSetMaxSmallTableCapacity = 1024;
inline constexpr int StringHashSetTableSizeOffset = -1;
inline constexpr int StringHashSetTableSizeMaskOffset = -2;
inline constexpr int StringHashSetKeyCountOffset = -3;
inline constexpr int StringHashSetDeletedCountOffset = -4;

StringImpl* StringHashSetDeletedBucket();
unsigned ASCIICaseInsensitiveStringHash(const StringImpl* key);
bool EqualIgnoringASCIICase(const StringImpl* a, const StringImpl* b);
unsigned StringHashSetTableSize(const ASCIICaseInsensitiveStringHashSet& set);
unsigned StringHashSetTableSizeMask(const ASCIICaseInsensitiveStringHashSet& set);
unsigned StringHashSetKeyCount(const ASCIICaseInsensitiveStringHashSet& set);
unsigned StringHashSetDeletedCount(const ASCIICaseInsensitiveStringHashSet& set);
StringImpl* const* StringHashSetFind(const ASCIICaseInsensitiveStringHashSet& set, const StringImpl* key, HashTableProbe probe);
bool StringHashSetAdd(ASCIICaseInsensitiveStringHashSet& set, StringImpl* key, HashTableProbe probe);

static_assert(sizeof(ASCIICaseInsensitiveStringHashSet) == 8);
static_assert(alignof(ASCIICaseInsensitiveStringHashSet) == 8);
static_assert(offsetof(ASCIICaseInsensitiveStringHashSet, table) == 0);
static_assert(std::is_trivially_copyable_v<ASCIICaseInsensitiveStringHashSet>);
static_assert(StringHashSetMetadataSize == 16);
static_assert(StringHashSetMetadataSize % alignof(StringImpl*) == 0);

}  // namespace NKWebKit::WtfAbi
