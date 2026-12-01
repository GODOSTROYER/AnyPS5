#include "prx/libc/include/general/VabiMacros.hpp"
#include "prx/libSceNKWebKit/include/KeyframeValueListExports.hpp"
#include "prx/libSceNKWebKit/include/WtfExports.hpp"

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <stdexcept>
#include <vector>

using NKWebKit::WebCoreAbi::AnimationValue;
using NKWebKit::WebCoreAbi::KeyframeValueList;

static void Check(bool value, int line) {
    if (!value) {
        std::fprintf(stderr, "keyframe value list check failed at line %d\n", line);
        std::fflush(stderr);
        std::_Exit(1);
    }
}
#define Require(value) Check((value), __LINE__)

static void Insert(KeyframeValueList& list, const AnimationValue* value) {
    const AnimationValue* holder = value;
    _ZN7WebCore17KeyframeValueList6insertESt10unique_ptrIKNS_14AnimationValueESt14default_deleteIS3_EE(&list, &holder);
    Check(holder == nullptr, __LINE__);
}

static void Release(KeyframeValueList& list) {
    if (list.values.buffer) _ZN3WTF8fastFreeEPv(list.values.buffer);
    list.values.buffer = nullptr;
    list.values.capacity = 0;
    list.values.size = 0;
}

template <typename TFunction>
static bool Throws(TFunction function) {
    try {
        function();
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

int main() {
    std::vector<AnimationValue> storage(64);
    for (std::size_t i = 0; i < storage.size(); ++i) storage[i] = AnimationValue{nullptr, 0.0, nullptr};

    {
        KeyframeValueList list{};
        list.property = 2;
        const double keys[] = {0.5, 0.0, 1.0, 0.25, 0.5, 0.75, 0.0};
        for (std::size_t i = 0; i < 7; ++i) {
            storage[i].keyTime = keys[i];
            Insert(list, &storage[i]);
        }
        Require(list.values.size == 7 && list.values.capacity == 16 && list.property == 2);
        const AnimationValue* expected[] = {&storage[1], &storage[6], &storage[3], &storage[0], &storage[4], &storage[5], &storage[2]};
        for (std::size_t i = 0; i < 7; ++i) Require(list.values.buffer[i] == expected[i]);
        Release(list);
    }

    {
        KeyframeValueList list{};
        for (unsigned i = 0; i < 16; ++i) {
            storage[i].keyTime = static_cast<double>(i);
            Insert(list, &storage[i]);
        }
        Require(list.values.capacity == 16);
        storage[16].keyTime = -1.0;
        Insert(list, &storage[16]);
        Require(list.values.size == 17 && list.values.capacity == 21);
        Require(list.values.buffer[0] == &storage[16]);
        for (unsigned i = 0; i < 16; ++i) Require(list.values.buffer[i + 1] == &storage[i]);
        for (unsigned i = 17; i < 22; ++i) {
            storage[i].keyTime = 100.0 + i;
            Insert(list, &storage[i]);
        }
        Require(list.values.size == 22 && list.values.capacity == 27);
        Release(list);
    }

    {
        KeyframeValueList list{};
        list.values.buffer = static_cast<const AnimationValue**>(_ZN3WTF10fastMallocEm(2 * sizeof(const AnimationValue*)));
        list.values.capacity = 2;
        storage[0].keyTime = 1.0;
        Insert(list, &storage[0]);
        Require(list.values.capacity == 2 && list.values.size == 1);
        storage[1].keyTime = 2.0;
        Insert(list, &storage[1]);
        Require(list.values.capacity == 2 && list.values.size == 2);
        storage[2].keyTime = 1.5;
        Insert(list, &storage[2]);
        Require(list.values.capacity == 16 && list.values.size == 3);
        Require(list.values.buffer[0] == &storage[0] && list.values.buffer[1] == &storage[2] && list.values.buffer[2] == &storage[1]);
        Release(list);
    }

    {
        KeyframeValueList list{};
        storage[0].keyTime = std::numeric_limits<double>::quiet_NaN();
        storage[1].keyTime = 0.0;
        Insert(list, &storage[0]);
        Insert(list, &storage[1]);
        Require(list.values.buffer[0] == &storage[0] && list.values.buffer[1] == &storage[1]);
        storage[2].keyTime = -1.0;
        Insert(list, &storage[2]);
        Require(list.values.buffer[0] == &storage[0] && list.values.buffer[1] == &storage[2] && list.values.buffer[2] == &storage[1]);
        Release(list);
    }

    {
        KeyframeValueList list{};
        Insert(list, nullptr);
        Require(list.values.size == 1 && list.values.buffer[0] == nullptr);
        const AnimationValue* holder = &storage[0];
        Require(Throws([&] { _ZN7WebCore17KeyframeValueList6insertESt10unique_ptrIKNS_14AnimationValueESt14default_deleteIS3_EE(&list, &holder); }));
        Require(holder == &storage[0] && list.values.size == 1);
        Release(list);
        storage[0].keyTime = 0.0;
        Insert(list, &storage[0]);
        holder = nullptr;
        Require(Throws([&] { _ZN7WebCore17KeyframeValueList6insertESt10unique_ptrIKNS_14AnimationValueESt14default_deleteIS3_EE(&list, &holder); }));
        Require(list.values.size == 1);
        Require(Throws([&] { _ZN7WebCore17KeyframeValueList6insertESt10unique_ptrIKNS_14AnimationValueESt14default_deleteIS3_EE(&list, nullptr); }));
        Require(Throws([&] { _ZN7WebCore17KeyframeValueList6insertESt10unique_ptrIKNS_14AnimationValueESt14default_deleteIS3_EE(nullptr, &holder); }));
        Release(list);
        list.values.size = 1;
        holder = &storage[0];
        Require(Throws([&] { _ZN7WebCore17KeyframeValueList6insertESt10unique_ptrIKNS_14AnimationValueESt14default_deleteIS3_EE(&list, &holder); }));
        list.values.size = 0;
    }
    return 0;
}
