#include "prx/libSceNKWebKit/libSceNKWebKit.hpp"
#include "prx/libSceNKWebKit/include/MimeTypeListsExports.hpp"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {

using namespace NKWebKit::WtfAbi;

void Check(bool value, int line) {
    if (!value) {
        std::fprintf(stderr, "MimeTypeLists check failed at line %d\n", line);
        std::abort();
    }
}
#define Require(value) Check((value), __LINE__)

struct ExpectedKey {
    const char* text;
    unsigned bucket;
    unsigned hash;
};

constexpr std::array<ExpectedKey, 4> SystemPreviewKeys{{
        {"model/vnd.usdz+zip", 7, 0x07926f},
        {"model/usd", 3, 0x9c241b},
        {"model/vnd.pixar.usd", 2, 0xbbb292},
        {"model/vnd.reality", 4, 0x6c851c},
}};

constexpr std::array<ExpectedKey, 29> SupportedNonImageKeys{{
        {"text/html", 7, 0x7c6b07},
        {"text/xml", 14, 0x76dc8d},
        {"text/xsl", 60, 0xff9cbc},
        {"text/plain", 42, 0x71fb6a},
        {"text/", 4, 0x1c1704},
        {"application/xml", 19, 0xe13053},
        {"application/xhtml+xml", 61, 0x87587d},
        {"application/vnd.wap.xhtml+xml", 25, 0x48a559},
        {"application/rss+xml", 59, 0xa95f3b},
        {"application/atom+xml", 5, 0x871f85},
        {"application/json", 13, 0x39bf4d},
        {"image/svg+xml", 8, 0x119d47},
        {"multipart/x-mixed-replace", 51, 0x651fb3},
        {"application/ecmascript", 62, 0xb1513e},
        {"application/javascript", 21, 0x02b3d5},
        {"application/x-ecmascript", 56, 0x246df8},
        {"application/x-javascript", 12, 0x3a768c},
        {"text/ecmascript", 33, 0xc026e1},
        {"text/javascript", 22, 0x062cd5},
        {"text/javascript1.0", 49, 0xbbd1f1},
        {"text/javascript1.1", 24, 0x9ac895},
        {"text/javascript1.2", 10, 0xba3c0a},
        {"text/javascript1.3", 37, 0xda1865},
        {"text/javascript1.4", 3, 0x2e3483},
        {"text/javascript1.5", 46, 0x585dee},
        {"text/jscript", 63, 0x556c3f},
        {"text/livescript", 43, 0xda30ea},
        {"text/x-ecmascript", 47, 0xeb372f},
        {"text/x-javascript", 17, 0x50eb87},
}};

const unsigned* Metadata(const ASCIICaseInsensitiveStringHashSet& set) {
    return reinterpret_cast<const unsigned*>(set.table);
}

char Lower(char character) {
    return character >= 'A' && character <= 'Z' ? static_cast<char>(character | 0x20) : character;
}

bool SameIgnoringCase(const StringImpl* bucket, std::string_view text) {
    if (bucket->length != text.size() || !(bucket->hashAndFlags & 4)) return false;
    const auto* characters = static_cast<const char*>(bucket->data);
    for (unsigned i = 0; i < bucket->length; ++i) {
        if (Lower(characters[i]) != Lower(text[i])) return false;
    }
    return true;
}

unsigned StepAfterDoubleHash(unsigned key) {
    key = ~key + (key >> 23);
    key ^= (key << 12);
    key ^= (key >> 7);
    key ^= (key << 2);
    key ^= (key >> 20);
    return 1 | key;
}

int Contains(const ASCIICaseInsensitiveStringHashSet& set, unsigned hash, std::string_view text, bool doubleHash) {
    const unsigned mask = Metadata(set)[-2];
    unsigned index = hash & mask;
    unsigned step = 0;
    for (unsigned probes = 0; probes <= mask; ++probes) {
        const StringImpl* bucket = set.table[index];
        if (!bucket) return -1;
        if (bucket != reinterpret_cast<const StringImpl*>(~std::uintptr_t{0}) && SameIgnoringCase(bucket, text))
            return static_cast<int>(index);
        if (doubleHash) {
            if (!step) step = StepAfterDoubleHash(hash);
        } else {
            ++step;
        }
        index = (index + step) & mask;
    }
    return -1;
}

template <std::size_t Count>
void CheckSet(const ASCIICaseInsensitiveStringHashSet& set, const std::array<ExpectedKey, Count>& keys, unsigned tableSize, bool doubleHash) {
    Require(set.table != nullptr);
    Require(Metadata(set)[-1] == tableSize);
    Require(Metadata(set)[-2] == tableSize - 1);
    Require(Metadata(set)[-3] == Count);
    Require(Metadata(set)[-4] == 0);
    unsigned occupied = 0;
    for (unsigned i = 0; i < tableSize; ++i) occupied += set.table[i] != nullptr;
    Require(occupied == Count);
    for (const ExpectedKey& key : keys) {
        const StringImpl* bucket = set.table[key.bucket];
        Require(bucket != nullptr);
        Require(bucket->length == std::strlen(key.text));
        Require(std::memcmp(bucket->data, key.text, bucket->length) == 0);
        Require(bucket->refCount == 3);
        Require((bucket->hashAndFlags & 255) == 12);
        Require(ASCIICaseInsensitiveStringHash(bucket) == key.hash);
        Require(Contains(set, key.hash, key.text, doubleHash) == static_cast<int>(key.bucket));
        Require(StringHashSetFind(set, bucket, doubleHash ? HashTableProbe::DoubleHash : HashTableProbe::Quadratic) == set.table + key.bucket);
        unsigned byteLength = 0;
        unsigned utf16Length = 0;
        const unsigned caseSensitiveHash = _ZN3WTF7Unicode51calculateStringHashAndLengthFromUTF8MaskingTop8BitsEPKcS2_RjS3_(
            key.text, key.text + std::strlen(key.text), byteLength, utf16Length);
        Require((bucket->hashAndFlags >> 8) == caseSensitiveHash);
    }
}

void TestSystemPreview() {
    const ASCIICaseInsensitiveStringHashSet& set = _ZN7WebCore16MIMETypeRegistry22systemPreviewMIMETypesEv();
    Require(&set == &_ZN7WebCore16MIMETypeRegistry22systemPreviewMIMETypesEv());
    CheckSet(set, SystemPreviewKeys, 8, true);
    const std::string_view upper = "MODEL/USD";
    StringImpl query{1, static_cast<unsigned>(upper.size()), upper.data(), 12};
    Require(StringHashSetFind(set, &query, HashTableProbe::DoubleHash) == set.table + 3);
    const std::string_view other = "model/gltf";
    StringImpl missing{1, static_cast<unsigned>(other.size()), other.data(), 12};
    Require(!StringHashSetFind(set, &missing, HashTableProbe::DoubleHash));
}

template <typename Action>
bool ThrowsRuntimeError(Action action) {
    try {
        action();
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

void TestSupportedNonImage() {
    static std::array<StringImpl, SupportedNonImageKeys.size()> keys;
    ASCIICaseInsensitiveStringHashSet set{nullptr};
    for (std::size_t i = 0; i < keys.size(); ++i) {
        const char* text = SupportedNonImageKeys[i].text;
        keys[i] = StringImpl{1, static_cast<unsigned>(std::strlen(text)), text, 12};
        _ZNK3WTF10StringImpl12hashSlowCaseEv(&keys[i]);
        Require(StringHashSetAdd(set, &keys[i], HashTableProbe::Quadratic));
    }
    CheckSet(set, SupportedNonImageKeys, 64, false);
    std::vector<std::string_view> missedByDoubleHash;
    for (std::size_t i = 0; i < keys.size(); ++i) {
        const ExpectedKey& key = SupportedNonImageKeys[i];
        const bool missed = Contains(set, key.hash, key.text, true) < 0;
        Require(missed == !StringHashSetFind(set, &keys[i], HashTableProbe::DoubleHash));
        if (missed) missedByDoubleHash.emplace_back(key.text);
    }
    const std::vector<std::string_view> expectedMisses{
            "text/xml", "image/svg+xml", "text/javascript", "text/javascript1.1", "text/livescript", "text/x-javascript"};
    Require(missedByDoubleHash == expectedMisses);
    Require(ThrowsRuntimeError([] { _ZN7WebCore16MIMETypeRegistry26supportedNonImageMIMETypesEv(); }));
}

}  // namespace

int main() {
    TestSystemPreview();
    TestSupportedNonImage();
    return 0;
}
