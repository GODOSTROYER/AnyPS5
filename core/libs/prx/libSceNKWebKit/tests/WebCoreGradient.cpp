#include "prx/libc/include/general/VabiMacros.hpp"
#include "prx/libSceNKWebKit/include/WebCoreGradientExports.hpp"
#include "prx/libSceNKWebKit/include/WtfExports.hpp"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <new>
#include <stdexcept>

using NKWebKit::WebCoreAbi::kLegacyInvalidInlineColor;
using NKWebKit::WebCoreAbi::kLegacyValidInlineColor;
using NKWebKit::WebCoreAbi::LegacyColor;
using NKWebKit::WebCoreAbi::LegacyExtendedColor;
using NKWebKit::WebCoreAbi::LegacyGradient;
using NKWebKit::WebCoreAbi::LegacyGradientColorStop;
using NKWebKit::WebCoreAbi::LegacyGradientColorStopVector;
using NKWebKit::WebCoreAbi::LegacyGradientConicData;
using NKWebKit::WebCoreAbi::LegacyGradientData;
using NKWebKit::WebCoreAbi::LegacyGradientLinearData;
using NKWebKit::WebCoreAbi::LegacyGradientRadialData;
using NKWebKit::WebCoreAbi::LegacyGradientRef;

static void Check(bool value, int line) {
    if (!value) {
        std::fprintf(stderr, "WebCore::Gradient check failed at line %d\n", line);
        std::abort();
    }
}
#define Require(value) Check((value), __LINE__)

template<typename Action>
static bool ThrowsInvalidArgument(Action action) {
    try {
        action();
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

static constexpr auto Create = &_ZN7WebCore8Gradient6createEON3WTF7VariantIJNS0_10LinearDataENS0_10RadialDataENS0_9ConicDataEEEE;
static constexpr auto AddColorStop = &_ZN7WebCore8Gradient12addColorStopEONS0_9ColorStopE;
static constexpr auto SetSortedColorStops = &_ZN7WebCore8Gradient19setSortedColorStopsEON3WTF6VectorINS0_9ColorStopELm2ENS1_15CrashOnOverflowELm16ENS1_10FastMallocEEE;
static constexpr auto SetSpreadMethod = &_ZN7WebCore8Gradient15setSpreadMethodENS_20GradientSpreadMethodE;
static constexpr auto SetGradientSpaceTransform = &_ZN7WebCore8Gradient25setGradientSpaceTransformERKNS_15AffineTransformE;

static LegacyColor Inline(std::uint32_t rgba) {
    return LegacyColor{(static_cast<std::uint64_t>(rgba) << 32) | kLegacyValidInlineColor};
}

static LegacyExtendedColor* NewExtended(unsigned refCount, float alpha) {
    auto* extended = static_cast<LegacyExtendedColor*>(_ZN3WTF10fastMallocEm(sizeof(LegacyExtendedColor)));
    *extended = LegacyExtendedColor{refCount, {0.25f, 0.5f, 0.75f, alpha}, 2};
    return extended;
}

static LegacyColor Extended(LegacyExtendedColor* extended) {
    return LegacyColor{static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(extended))};
}

static LegacyGradientData Linear(float x0, float y0, float x1, float y1) {
    LegacyGradientData data{};
    const LegacyGradientLinearData linear{{x0, y0}, {x1, y1}};
    std::memcpy(data.storage.data(), &linear, sizeof(linear));
    data.index = 0;
    return data;
}

static void InitVector(LegacyGradientColorStopVector& vector) {
    vector = LegacyGradientColorStopVector{};
    vector.buffer = vector.InlineBuffer();
    vector.capacity = 2;
    vector.size = 0;
}

static void DestroyVector(LegacyGradientColorStopVector& vector) {
    for (unsigned i = 0; i < vector.size; ++i) {
        const LegacyColor color = vector.buffer[i].color;
        if (!(color.colorData & kLegacyInvalidInlineColor)) {
            auto* extended = reinterpret_cast<LegacyExtendedColor*>(static_cast<std::uintptr_t>(color.colorData));
            if (!--extended->refCount) _ZN3WTF8fastFreeEPv(extended);
        }
    }
    if (vector.buffer && vector.buffer != vector.InlineBuffer()) _ZN3WTF8fastFreeEPv(vector.buffer);
}

static void TestCreate() {
    {
        LegacyGradientData data = Linear(1, 2, 3, 4);
        const LegacyGradientRef gradient = Create(&data);
        Require(gradient.ptr != nullptr);
        Require(gradient.ptr->refCount == 1);
        Require(gradient.ptr->data.index == 0);
        LegacyGradientLinearData linear{};
        std::memcpy(&linear, gradient.ptr->data.storage.data(), sizeof(linear));
        Require(linear.point0.m_x == 1 && linear.point0.m_y == 2 && linear.point1.m_x == 3 && linear.point1.m_y == 4);
        Require(gradient.ptr->stops.buffer == gradient.ptr->stops.InlineBuffer());
        Require(gradient.ptr->stops.capacity == 2 && gradient.ptr->stops.size == 0);
        Require(!gradient.ptr->stopsSorted && gradient.ptr->spreadMethod == 0 && gradient.ptr->cachedHash == 0);
        const double identity[6] = {1, 0, 0, 1, 0, 0};
        for (int i = 0; i < 6; ++i) Require(gradient.ptr->gradientSpaceTransformation.m_transform[i] == identity[i]);
        Require(data.index == 0);
    }
    {
        LegacyGradientData data{};
        const LegacyGradientRadialData radial{{1, 2}, {3, 4}, 5, 6, 0.5f};
        std::memcpy(data.storage.data(), &radial, sizeof(radial));
        data.index = 1;
        const LegacyGradientRef gradient = Create(&data);
        LegacyGradientRadialData copy{};
        std::memcpy(&copy, gradient.ptr->data.storage.data(), sizeof(copy));
        Require(gradient.ptr->data.index == 1 && copy.startRadius == 5 && copy.endRadius == 6 && copy.aspectRatio == 0.5f && copy.point1.m_y == 4);
    }
    {
        LegacyGradientData data{};
        const LegacyGradientConicData conic{{7, 8}, 1.25f};
        std::memcpy(data.storage.data(), &conic, sizeof(conic));
        data.index = 2;
        const LegacyGradientRef gradient = Create(&data);
        LegacyGradientConicData copy{};
        std::memcpy(&copy, gradient.ptr->data.storage.data(), sizeof(copy));
        Require(gradient.ptr->data.index == 2 && copy.point0.m_x == 7 && copy.angleRadians == 1.25f);
    }
    {
        LegacyGradientData data{};
        data.index = -1;
        const LegacyGradientRef gradient = Create(&data);
        Require(gradient.ptr->data.index == -1);
    }
    {
        LegacyGradientData data{};
        data.index = 3;
        Require(ThrowsInvalidArgument([&] { const LegacyGradientRef gradient = Create(&data); }));
        Require(ThrowsInvalidArgument([] { const LegacyGradientRef gradient = Create(nullptr); }));
    }
    {
        LegacyGradientData data = Linear(0, 0, 1, 1);
        LegacyGradientRef first = Create(&data);
        first.ptr->refCount = 2;
        {
            LegacyGradientRef second(first.ptr);
        }
        Require(first.ptr->refCount == 1);
    }
}

static void TestAddColorStop() {
    LegacyGradientData data = Linear(0, 0, 1, 0);
    const LegacyGradientRef gradient = Create(&data);
    LegacyGradient& g = *gradient.ptr;
    g.stopsSorted = true;
    g.cachedHash = 99;
    LegacyGradientColorStop stop{0.5f, Inline(0x11223344)};
    AddColorStop(&g, &stop);
    Require(stop.color.colorData == kLegacyInvalidInlineColor && stop.offset == 0.5f);
    Require(g.stops.size == 1 && g.stops.buffer == g.stops.InlineBuffer());
    Require(g.stops.buffer[0].offset == 0.5f && g.stops.buffer[0].color.colorData == Inline(0x11223344).colorData);
    Require(!g.stopsSorted && g.cachedHash == 0);

    LegacyExtendedColor* extended = NewExtended(2, 1.0f);
    stop = LegacyGradientColorStop{0.25f, Extended(extended)};
    AddColorStop(&g, &stop);
    Require(stop.color.colorData == kLegacyInvalidInlineColor && extended->refCount == 2);
    Require(g.stops.size == 2 && g.stops.capacity == 2 && g.stops.buffer == g.stops.InlineBuffer());

    stop = LegacyGradientColorStop{1.0f, Inline(0xAABBCCDD)};
    AddColorStop(&g, &stop);
    Require(g.stops.size == 3 && g.stops.capacity == 16 && g.stops.buffer != g.stops.InlineBuffer());
    Require(g.stops.buffer[0].offset == 0.5f && g.stops.buffer[1].offset == 0.25f && g.stops.buffer[2].offset == 1.0f);
    Require(g.stops.buffer[1].color.colorData == Extended(extended).colorData && extended->refCount == 2);
    Require(g.stops.InlineBuffer()[1].color.colorData == kLegacyInvalidInlineColor);

    for (int i = 0; i < 13; ++i) {
        stop = LegacyGradientColorStop{static_cast<float>(i), Inline(static_cast<std::uint32_t>(i))};
        AddColorStop(&g, &stop);
    }
    Require(g.stops.size == 16 && g.stops.capacity == 16);
    AddColorStop(&g, &g.stops.buffer[1]);
    Require(g.stops.size == 17 && g.stops.capacity == 21);
    Require(g.stops.buffer[16].offset == 0.25f && g.stops.buffer[16].color.colorData == Extended(extended).colorData);
    Require(g.stops.buffer[1].color.colorData == kLegacyInvalidInlineColor && extended->refCount == 2);

    Require(ThrowsInvalidArgument([&] { AddColorStop(nullptr, &stop); }));
    Require(ThrowsInvalidArgument([&] { AddColorStop(&g, nullptr); }));

    LegacyGradientData other = Linear(0, 0, 0, 1);
    {
        const LegacyGradientRef holder = Create(&other);
        LegacyExtendedColor* owned = NewExtended(1, 0.5f);
        LegacyGradientColorStop ownedStop{0.0f, Extended(owned)};
        AddColorStop(holder.ptr, &ownedStop);
        extended->refCount = 3;
        LegacyGradientColorStop sharedStop{0.0f, Extended(extended)};
        AddColorStop(holder.ptr, &sharedStop);
    }
    Require(extended->refCount == 2);
    extended->refCount = 1;
}

static void TestSetSortedColorStops() {
    LegacyGradientData data = Linear(0, 0, 1, 0);
    {
        const LegacyGradientRef gradient = Create(&data);
        LegacyGradient& g = *gradient.ptr;
        LegacyGradientColorStop stop{0.1f, Inline(0x01020304)};
        AddColorStop(&g, &stop);
        g.cachedHash = 5;
        LegacyGradientColorStopVector incoming;
        InitVector(incoming);
        incoming.buffer[0] = LegacyGradientColorStop{0.2f, Inline(0x0A0B0C0D)};
        incoming.buffer[1] = LegacyGradientColorStop{0.3f, Inline(0x0E0F1011)};
        incoming.size = 2;
        SetSortedColorStops(&g, &incoming);
        Require(g.stopsSorted && g.cachedHash == 0);
        Require(g.stops.buffer == g.stops.InlineBuffer() && g.stops.size == 2 && g.stops.capacity == 2);
        Require(g.stops.buffer[0].offset == 0.2f && g.stops.buffer[1].color.colorData == Inline(0x0E0F1011).colorData);
        Require(incoming.buffer == incoming.InlineBuffer() && incoming.size == 1);
        Require(incoming.buffer[0].offset == 0.1f && incoming.buffer[0].color.colorData == Inline(0x01020304).colorData);
        Require(incoming.buffer[1].color.colorData == kLegacyInvalidInlineColor);
        DestroyVector(incoming);
    }
    {
        const LegacyGradientRef gradient = Create(&data);
        LegacyGradient& g = *gradient.ptr;
        LegacyGradientColorStopVector incoming;
        InitVector(incoming);
        auto* heap = static_cast<LegacyGradientColorStop*>(_ZN3WTF10fastMallocEm(4 * sizeof(LegacyGradientColorStop)));
        LegacyExtendedColor* extended = NewExtended(1, 0.25f);
        heap[0] = LegacyGradientColorStop{0.0f, Extended(extended)};
        heap[1] = LegacyGradientColorStop{0.5f, Inline(0x55555555)};
        heap[2] = LegacyGradientColorStop{1.0f, Inline(0x66666666)};
        incoming.buffer = heap;
        incoming.capacity = 4;
        incoming.size = 3;
        LegacyGradientColorStop stop{0.9f, Inline(0x77777777)};
        AddColorStop(&g, &stop);
        SetSortedColorStops(&g, &incoming);
        Require(g.stops.buffer == heap && g.stops.capacity == 4 && g.stops.size == 3);
        Require(g.stops.buffer[0].color.colorData == Extended(extended).colorData && extended->refCount == 1);
        Require(incoming.buffer == incoming.InlineBuffer() && incoming.capacity == 2 && incoming.size == 1);
        Require(incoming.buffer[0].offset == 0.9f && incoming.buffer[0].color.colorData == Inline(0x77777777).colorData);
        DestroyVector(incoming);

        LegacyGradientColorStopVector back;
        InitVector(back);
        back.buffer[0] = LegacyGradientColorStop{0.4f, Inline(0x12121212)};
        back.size = 1;
        SetSortedColorStops(&g, &back);
        Require(g.stops.buffer == g.stops.InlineBuffer() && g.stops.size == 1 && g.stops.capacity == 2);
        Require(g.stops.buffer[0].offset == 0.4f);
        Require(back.buffer == heap && back.capacity == 4 && back.size == 3);
        DestroyVector(back);
    }
    {
        const LegacyGradientRef gradient = Create(&data);
        LegacyGradient& g = *gradient.ptr;
        LegacyExtendedColor* left = NewExtended(1, 1.0f);
        LegacyExtendedColor* right = NewExtended(1, 1.0f);
        LegacyGradientColorStop stop{0.1f, Extended(left)};
        AddColorStop(&g, &stop);
        LegacyGradientColorStopVector incoming;
        InitVector(incoming);
        incoming.buffer[0] = LegacyGradientColorStop{0.2f, Extended(right)};
        incoming.size = 1;
        SetSortedColorStops(&g, &incoming);
        Require(g.stops.buffer[0].offset == 0.2f && incoming.buffer[0].offset == 0.1f);
        Require(g.stops.buffer[0].color.colorData == Extended(right).colorData);
        Require(incoming.buffer[0].color.colorData == Extended(left).colorData);
        Require(left->refCount == 1 && right->refCount == 1);
        DestroyVector(incoming);
    }
    {
        const LegacyGradientRef gradient = Create(&data);
        LegacyGradientColorStopVector empty;
        InitVector(empty);
        Require(ThrowsInvalidArgument([&] { SetSortedColorStops(nullptr, &empty); }));
        Require(ThrowsInvalidArgument([&] { SetSortedColorStops(gradient.ptr, nullptr); }));
    }
}

static void TestSettersAndDestructors() {
    LegacyGradientData data = Linear(0, 0, 1, 0);
    const LegacyGradientRef gradient = Create(&data);
    LegacyGradient& g = *gradient.ptr;
    g.cachedHash = 7;
    SetSpreadMethod(&g, 0);
    Require(g.spreadMethod == 0 && g.cachedHash == 7);
    SetSpreadMethod(&g, 2);
    Require(g.spreadMethod == 2 && g.cachedHash == 0);
    Require(ThrowsInvalidArgument([] { SetSpreadMethod(nullptr, 1); }));

    g.cachedHash = 7;
    WebCore::AffineTransform transform{};
    transform.m_transform = {1.0, -0.0, 0.0, 1.0, 0.0, 0.0};
    SetGradientSpaceTransform(&g, &transform);
    Require(g.cachedHash == 7 && !std::signbit(g.gradientSpaceTransformation.m_transform[1]));
    transform.m_transform = {2.0, 0.0, 0.0, 3.0, 4.0, 5.0};
    SetGradientSpaceTransform(&g, &transform);
    Require(g.cachedHash == 0 && g.gradientSpaceTransformation.m_transform[5] == 5.0);
    g.cachedHash = 7;
    transform.m_transform[4] = std::numeric_limits<double>::quiet_NaN();
    SetGradientSpaceTransform(&g, &transform);
    Require(g.cachedHash == 0 && std::isnan(g.gradientSpaceTransformation.m_transform[4]));
    g.cachedHash = 7;
    SetGradientSpaceTransform(&g, &transform);
    Require(g.cachedHash == 0);
    Require(ThrowsInvalidArgument([&] { SetGradientSpaceTransform(nullptr, &transform); }));
    Require(ThrowsInvalidArgument([&] { SetGradientSpaceTransform(&g, nullptr); }));

    alignas(LegacyGradient) unsigned char storage[sizeof(LegacyGradient)];
    auto* local = new (storage) LegacyGradient{};
    local->refCount = 1;
    local->stops.buffer = local->stops.InlineBuffer();
    local->stops.capacity = 2;
    LegacyExtendedColor* extended = NewExtended(2, 0.0f);
    LegacyGradientColorStop stop{0.0f, Extended(extended)};
    AddColorStop(local, &stop);
    _ZN7WebCore8GradientD2Ev(local);
    Require(extended->refCount == 1);
    _ZN3WTF8fastFreeEPv(extended);
    Require(ThrowsInvalidArgument([] { _ZN7WebCore8GradientD1Ev(nullptr); }));
    Require(ThrowsInvalidArgument([] { _ZN7WebCore8GradientD2Ev(nullptr); }));

    local = new (storage) LegacyGradient{};
    local->stops.buffer = local->stops.InlineBuffer();
    local->stops.capacity = 2;
    local->stops.InlineBuffer()[0] = LegacyGradientColorStop{0.0f, LegacyColor{0}};
    local->stops.size = 1;
    Require(ThrowsInvalidArgument([&] { _ZN7WebCore8GradientD1Ev(local); }));
}

int main() {
    TestCreate();
    TestAddColorStop();
    TestSetSortedColorStops();
    TestSettersAndDestructors();
    std::puts("WebCore::Gradient tests passed");
    return 0;
}
