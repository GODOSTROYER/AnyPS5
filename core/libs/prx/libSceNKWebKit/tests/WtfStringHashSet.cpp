#include "prx/libSceNKWebKit/libSceNKWebKit.hpp"
#include "prx/libSceNKWebKit/src/WtfStringHashSetAbi.hpp"

#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using namespace NKWebKit::WtfAbi;

void Check(bool value, int line) {
    if (!value) {
        std::fprintf(stderr, "WtfStringHashSet check failed at line %d\n", line);
        std::abort();
    }
}
#define Require(value) Check((value), __LINE__)

template <typename Action>
bool ThrowsInvalidArgument(Action action) {
    try {
        action();
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

StringImpl Latin1(const std::string& text) {
    return StringImpl{1, static_cast<unsigned>(text.size()), text.c_str(), 12};
}

StringImpl Utf16(const std::u16string& text) {
    return StringImpl{1, static_cast<unsigned>(text.size()), text.c_str(), 8};
}

unsigned IndexOf(const ASCIICaseInsensitiveStringHashSet& set, StringImpl* const* entry) {
    return static_cast<unsigned>(entry - set.table);
}

void FreeTable(ASCIICaseInsensitiveStringHashSet& set) {
    if (set.table) _ZN3WTF8fastFreeEPv(reinterpret_cast<char*>(set.table) - StringHashSetMetadataSize);
    set.table = nullptr;
}

void TestHash() {
    const std::string empty;
    const std::string lower = "text/html";
    const std::string upper = "TEXT/HTML";
    const std::u16string wide = u"Text/HTML";
    const std::string letter = "A";
    StringImpl emptyImpl = Latin1(empty);
    StringImpl lowerImpl = Latin1(lower);
    StringImpl upperImpl = Latin1(upper);
    StringImpl wideImpl = Utf16(wide);
    StringImpl letterImpl = Latin1(letter);
    Require(ASCIICaseInsensitiveStringHash(&emptyImpl) == 0xec889e);
    Require(ASCIICaseInsensitiveStringHash(&lowerImpl) == 0x7c6b07);
    Require(ASCIICaseInsensitiveStringHash(&upperImpl) == 0x7c6b07);
    Require(ASCIICaseInsensitiveStringHash(&wideImpl) == 0x7c6b07);
    Require(ASCIICaseInsensitiveStringHash(&letterImpl) == 0x95343b);
    Require(EqualIgnoringASCIICase(&lowerImpl, &upperImpl));
    Require(EqualIgnoringASCIICase(&wideImpl, &lowerImpl));
    Require(!EqualIgnoringASCIICase(&lowerImpl, &letterImpl));
    Require((lowerImpl.hashAndFlags >> 8) == 0);
    Require(ThrowsInvalidArgument([] { ASCIICaseInsensitiveStringHash(nullptr); }));
    Require(ThrowsInvalidArgument([] { ASCIICaseInsensitiveStringHash(StringHashSetDeletedBucket()); }));
}

void TestLayout(HashTableProbe probe, unsigned expectedChecksum, const unsigned (&expectedIndices)[4]) {
    std::vector<std::string> texts;
    for (unsigned i = 0; i < 100; ++i) texts.push_back("key" + std::to_string(i));
    std::vector<StringImpl> keys;
    keys.reserve(texts.size());
    for (const auto& text : texts) keys.push_back(Latin1(text));
    ASCIICaseInsensitiveStringHashSet set{nullptr};
    Require(!StringHashSetFind(set, &keys[0], probe));
    Require(StringHashSetTableSize(set) == 0 && StringHashSetKeyCount(set) == 0);
    for (auto& key : keys) Require(StringHashSetAdd(set, &key, probe));
    Require(StringHashSetTableSize(set) == 256);
    Require(StringHashSetTableSizeMask(set) == 255);
    Require(StringHashSetKeyCount(set) == 100);
    Require(StringHashSetDeletedCount(set) == 0);
    unsigned checksum = 0;
    for (unsigned i = 0; i < keys.size(); ++i) {
        StringImpl* const* entry = StringHashSetFind(set, &keys[i], probe);
        Require(entry && *entry == &keys[i]);
        Require(keys[i].refCount == 3);
        checksum += i * (IndexOf(set, entry) + 1);
    }
    Require(checksum == expectedChecksum);
    const unsigned probes[4] = {0, 1, 50, 99};
    for (unsigned i = 0; i < 4; ++i) Require(IndexOf(set, StringHashSetFind(set, &keys[probes[i]], probe)) == expectedIndices[i]);
    unsigned occupied = 0;
    for (unsigned i = 0; i < StringHashSetTableSize(set); ++i) occupied += set.table[i] != nullptr;
    Require(occupied == 100);

    const std::string upperText = "KEY42";
    StringImpl upper = Latin1(upperText);
    Require(StringHashSetFind(set, &upper, probe) && *StringHashSetFind(set, &upper, probe) == &keys[42]);
    Require(!StringHashSetAdd(set, &upper, probe));
    Require(upper.refCount == 1 && keys[42].refCount == 3);
    const std::string missingText = "key100";
    StringImpl missing = Latin1(missingText);
    Require(!StringHashSetFind(set, &missing, probe));

    StringImpl** removed = const_cast<StringImpl**>(StringHashSetFind(set, &keys[7], probe));
    const unsigned removedIndex = IndexOf(set, removed);
    *removed = StringHashSetDeletedBucket();
    keys[7].refCount -= 2;
    reinterpret_cast<unsigned*>(set.table)[StringHashSetDeletedCountOffset] += 1;
    reinterpret_cast<unsigned*>(set.table)[StringHashSetKeyCountOffset] -= 1;
    Require(!StringHashSetFind(set, &keys[7], probe));
    Require(StringHashSetFind(set, &keys[8], probe));
    Require(StringHashSetAdd(set, &keys[7], probe));
    Require(IndexOf(set, StringHashSetFind(set, &keys[7], probe)) == removedIndex);
    Require(StringHashSetDeletedCount(set) == 0 && StringHashSetKeyCount(set) == 100);
    Require(ThrowsInvalidArgument([&] { StringHashSetAdd(set, nullptr, probe); }));
    FreeTable(set);
}

}  // namespace

int main() {
    TestHash();
    TestLayout(HashTableProbe::Quadratic, 599938, {244, 157, 213, 60});
    TestLayout(HashTableProbe::DoubleHash, 647510, {244, 195, 210, 60});
    return 0;
}
