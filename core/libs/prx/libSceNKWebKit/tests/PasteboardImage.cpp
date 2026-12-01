#include "prx/libSceNKWebKit/libSceNKWebKit.hpp"
#include "prx/libSceNKWebKit/include/PasteboardImageExports.hpp"

#include <atomic>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

namespace {

using NKWebKit::WebCoreAbi::LegacyImage;
using NKWebKit::WebCoreAbi::LegacyPasteboardImage;
using NKWebKit::WebCoreAbi::LegacySharedBuffer;
using NKWebKit::WtfAbi::StringImpl;

void Check(bool value, int line) {
    if (!value) {
        std::fprintf(stderr, "PasteboardImage check failed at line %d\n", line);
        std::abort();
    }
}
#define Require(value) Check((value), __LINE__)

template <typename Exception, typename Action>
bool Throws(Action action) {
    try {
        action();
    } catch (const Exception&) {
        return true;
    }
    return false;
}

LegacyImage* deletedImage = nullptr;
unsigned deleteCalls = 0;

void APS5_VABI ImageCompleteDestructor(LegacyImage*) {
    std::abort();
}

void APS5_VABI ImageDeletingDestructor(LegacyImage* self) {
    deletedImage = self;
    ++deleteCalls;
}

const void* const ImageVtable[] = {
    reinterpret_cast<const void*>(&ImageCompleteDestructor),
    reinterpret_cast<const void*>(&ImageDeletingDestructor),
};

StringImpl* NewString(const char* text) {
    NKWebKit::WtfAbi::String string = _ZN3WTF10StringImpl6createEPKhj(
        reinterpret_cast<const unsigned char*>(text), static_cast<unsigned>(std::strlen(text)));
    return std::exchange(string.impl, nullptr);
}

StringImpl* Retained(StringImpl* impl) {
    impl->refCount += 2;
    return impl;
}

template <typename T>
T* NewBuffer(unsigned capacity) {
    return static_cast<T*>(_ZN3WTF10fastMallocEm(capacity * sizeof(T)));
}

void TestConstruct(void (APS5_VABI* construct)(LegacyPasteboardImage*)) {
    LegacyPasteboardImage image;
    std::memset(&image, 0xAB, sizeof(image));
    construct(&image);
    Require(image.image == nullptr);
    Require(image.url.url.impl == nullptr);
    Require(image.url.url.bits == 0);
    Require(image.url.url.userStart == 0 && image.url.url.userEnd == 0 && image.url.url.passwordEnd == 0);
    Require(image.url.url.hostEnd == 0 && image.url.url.pathAfterLastSlash == 0);
    Require(image.url.url.pathEnd == 0 && image.url.url.queryEnd == 0);
    Require(image.url.title == nullptr);
    Require(image.resourceData == nullptr);
    Require(image.resourceMIMEType == nullptr);
    Require(image.clientTypes.buffer == nullptr && image.clientTypes.capacity == 0 && image.clientTypes.size == 0);
    Require(image.clientData.buffer == nullptr && image.clientData.capacity == 0 && image.clientData.size == 0);
    Require(image.suggestedName == nullptr);
    Require(image.imageSize.m_width == 0.0f && image.imageSize.m_height == 0.0f);
    _ZN7WebCore15PasteboardImageD1Ev(&image);
    Require(Throws<std::invalid_argument>([&] { construct(nullptr); }));
}

void TestDestroy(void (APS5_VABI* destroy)(LegacyPasteboardImage*), unsigned imageReferences) {
    LegacyPasteboardImage image;
    _ZN7WebCore15PasteboardImageC2Ev(&image);
    LegacyImage guestImage{ImageVtable, imageReferences};
    LegacySharedBuffer shared{3};
    LegacySharedBuffer client{2};
    StringImpl* urlString = Retained(NewString("https://example.test/a.png"));
    StringImpl* title = Retained(NewString("title"));
    StringImpl* mimeType = Retained(NewString("image/png"));
    StringImpl* type0 = Retained(NewString("public.png"));
    StringImpl* type1 = Retained(NewString("public.url"));
    StringImpl* name = Retained(NewString("a.png"));
    image.image = &guestImage;
    image.url.url.impl = urlString;
    image.url.title = title;
    image.resourceData = &shared;
    image.resourceMIMEType = mimeType;
    image.clientTypes = {NewBuffer<StringImpl*>(4), 4, 2};
    image.clientTypes.buffer[0] = type0;
    image.clientTypes.buffer[1] = type1;
    image.clientData = {NewBuffer<LegacySharedBuffer*>(2), 2, 2};
    image.clientData.buffer[0] = &shared;
    image.clientData.buffer[1] = &client;
    image.suggestedName = name;
    image.imageSize = {16.0f, 9.0f};
    deletedImage = nullptr;
    deleteCalls = 0;
    destroy(&image);
    Require(shared.refCount == 1);
    Require(client.refCount == 1);
    for (StringImpl* impl : {urlString, title, mimeType, type0, type1, name}) {
        Require(impl->refCount == 2);
        NKWebKit::WtfAbi::Release(impl);
    }
    if (imageReferences == 1) {
        Require(deleteCalls == 1 && deletedImage == &guestImage);
        Require(guestImage.refCount == 1);
    } else {
        Require(deleteCalls == 0);
        Require(guestImage.refCount == imageReferences - 1);
    }
}

void TestLastSharedBufferReference() {
    LegacyPasteboardImage image;
    _ZN7WebCore15PasteboardImageC1Ev(&image);
    LegacyImage guestImage{ImageVtable, 2};
    LegacySharedBuffer shared{2};
    StringImpl* name = Retained(NewString("b.png"));
    image.image = &guestImage;
    image.resourceData = &shared;
    image.clientData = {NewBuffer<LegacySharedBuffer*>(1), 1, 1};
    image.clientData.buffer[0] = &shared;
    image.suggestedName = name;
    Require(Throws<std::runtime_error>([&] { _ZN7WebCore15PasteboardImageD1Ev(&image); }));
    Require(shared.refCount == 2);
    Require(guestImage.refCount == 2);
    Require(name->refCount == 4);
    image.resourceData = nullptr;
    _ZN7WebCore15PasteboardImageD2Ev(&image);
    Require(shared.refCount == 1);
    Require(guestImage.refCount == 1);
    Require(name->refCount == 2);
    NKWebKit::WtfAbi::Release(name);

    LegacyPasteboardImage single;
    _ZN7WebCore15PasteboardImageC1Ev(&single);
    LegacySharedBuffer last{1};
    single.resourceData = &last;
    Require(Throws<std::runtime_error>([&] { _ZN7WebCore15PasteboardImageD1Ev(&single); }));
    Require(last.refCount == 1);
}

void TestUnsupportedStrings() {
    LegacyImage guestImage{ImageVtable, 2};
    LegacySharedBuffer shared{2};
    StringImpl* name = Retained(NewString("c.png"));
    StringImpl lastAtom{2, 0, "", 16};
    StringImpl external{2, 0, "", 3};
    StringImpl aliasedAtom{4, 0, "", 16};
    struct SubstringImpl {
        StringImpl impl;
        StringImpl* base;
    };
    static_assert(offsetof(SubstringImpl, base) == 24);
    StringImpl substringBase{4, 0, "", 16};
    SubstringImpl substring{{2, 0, "", 2}, &substringBase};
    StringImpl released{0, 0, "", 0};

    LegacyPasteboardImage image;
    _ZN7WebCore15PasteboardImageC1Ev(&image);
    image.image = &guestImage;
    image.resourceData = &shared;
    image.url.title = name;
    image.clientTypes = {NewBuffer<StringImpl*>(2), 2, 0};
    StringImpl* const* types = image.clientTypes.buffer;

    const auto unchanged = [&] {
        Require(guestImage.refCount == 2 && shared.refCount == 2 && name->refCount == 4);
        Require(image.image == &guestImage && image.resourceData == &shared && image.url.title == name);
        Require(image.clientTypes.buffer == types && image.clientTypes.capacity == 2);
    };

    image.suggestedName = &lastAtom;
    Require(Throws<std::runtime_error>([&] { _ZN7WebCore15PasteboardImageD1Ev(&image); }));
    Require(lastAtom.refCount == 2);
    unchanged();
    image.suggestedName = nullptr;

    image.clientTypes.buffer[0] = &external;
    image.clientTypes.size = 1;
    Require(Throws<std::runtime_error>([&] { _ZN7WebCore15PasteboardImageD2Ev(&image); }));
    Require(external.refCount == 2);
    unchanged();
    image.clientTypes.size = 0;

    image.resourceMIMEType = &aliasedAtom;
    image.suggestedName = &aliasedAtom;
    Require(Throws<std::runtime_error>([&] { _ZN7WebCore15PasteboardImageD1Ev(&image); }));
    Require(aliasedAtom.refCount == 4);
    unchanged();

    image.resourceMIMEType = &substringBase;
    image.suggestedName = &substring.impl;
    Require(Throws<std::runtime_error>([&] { _ZN7WebCore15PasteboardImageD1Ev(&image); }));
    Require(substringBase.refCount == 4 && substring.impl.refCount == 2);
    unchanged();

    image.resourceMIMEType = nullptr;
    image.suggestedName = &released;
    Require(Throws<std::invalid_argument>([&] { _ZN7WebCore15PasteboardImageD1Ev(&image); }));
    unchanged();

    aliasedAtom.refCount = 6;
    image.resourceMIMEType = &aliasedAtom;
    image.suggestedName = &aliasedAtom;
    _ZN7WebCore15PasteboardImageD2Ev(&image);
    Require(aliasedAtom.refCount == 2);
    Require(guestImage.refCount == 1 && shared.refCount == 1 && name->refCount == 2);
    NKWebKit::WtfAbi::Release(name);
}

void TestConcurrentSharedBufferRelease() {
    constexpr unsigned typeCount = 2048;
    std::vector<StringImpl*> types;
    for (unsigned i = 0; i < typeCount; ++i) types.push_back(NewString("public.type"));
    unsigned releasedFirst = 0;
    for (unsigned iteration = 0; iteration < 200; ++iteration) {
        LegacySharedBuffer resource{2};
        LegacySharedBuffer client{2};
        LegacyPasteboardImage image;
        _ZN7WebCore15PasteboardImageC1Ev(&image);
        image.resourceData = &resource;
        image.clientData = {NewBuffer<LegacySharedBuffer*>(1), 1, 1};
        image.clientData.buffer[0] = &client;
        LegacySharedBuffer** clientBuffer = image.clientData.buffer;
        image.clientTypes = {NewBuffer<StringImpl*>(typeCount), typeCount, typeCount};
        StringImpl** typeBuffer = image.clientTypes.buffer;
        for (unsigned i = 0; i < typeCount; ++i) typeBuffer[i] = Retained(types[i]);

        std::atomic<bool> start{false};
        std::thread other([&] {
            while (!start.load(std::memory_order_acquire)) {}
            std::atomic_ref<unsigned>(client.refCount).fetch_sub(1);
        });
        start.store(true, std::memory_order_release);
        bool threw = false;
        try {
            _ZN7WebCore15PasteboardImageD1Ev(&image);
        } catch (const std::runtime_error&) {
            threw = true;
        }
        other.join();

        if (!threw) {
            Require(resource.refCount == 1 && client.refCount == 0);
            for (StringImpl* type : types) Require(type->refCount == 2);
            continue;
        }
        Require(client.refCount == 1);
        Require(image.clientData.buffer == clientBuffer && image.clientData.size == 1 && clientBuffer[0] == &client);
        Require(image.clientTypes.buffer == typeBuffer && image.clientTypes.size == typeCount);
        for (StringImpl* type : types) Require(type->refCount == 4);
        if (image.resourceData) {
            Require(image.resourceData == &resource && resource.refCount == 2);
        } else {
            Require(resource.refCount == 1);
            ++releasedFirst;
        }
        for (StringImpl* type : types) NKWebKit::WtfAbi::Release(type);
        _ZN3WTF8fastFreeEPv(typeBuffer);
        _ZN3WTF8fastFreeEPv(clientBuffer);
    }
    for (StringImpl* type : types) NKWebKit::WtfAbi::Release(type);
    std::fprintf(stderr, "PasteboardImage: %u destructions lost the race after the precheck\n", releasedFirst);
}

void TestInvalid() {
    Require(Throws<std::invalid_argument>([] { _ZN7WebCore15PasteboardImageD1Ev(nullptr); }));
    Require(Throws<std::invalid_argument>([] { _ZN7WebCore15PasteboardImageD2Ev(nullptr); }));
    LegacyPasteboardImage image;
    _ZN7WebCore15PasteboardImageC1Ev(&image);
    image.clientTypes = {nullptr, 0, 1};
    Require(Throws<std::invalid_argument>([&] { _ZN7WebCore15PasteboardImageD1Ev(&image); }));
    image.clientTypes = {nullptr, 0, 0};
    LegacyImage noVtable{nullptr, 1};
    image.image = &noVtable;
    Require(Throws<std::invalid_argument>([&] { _ZN7WebCore15PasteboardImageD1Ev(&image); }));
    Require(noVtable.refCount == 1);
    LegacyImage dead{ImageVtable, 0};
    image.image = &dead;
    Require(Throws<std::invalid_argument>([&] { _ZN7WebCore15PasteboardImageD1Ev(&image); }));
}

}  // namespace

int main() {
    TestConstruct(&_ZN7WebCore15PasteboardImageC1Ev);
    TestConstruct(&_ZN7WebCore15PasteboardImageC2Ev);
    TestDestroy(&_ZN7WebCore15PasteboardImageD1Ev, 1);
    TestDestroy(&_ZN7WebCore15PasteboardImageD2Ev, 3);
    TestLastSharedBufferReference();
    TestUnsupportedStrings();
    TestConcurrentSharedBufferRelease();
    TestInvalid();
    return 0;
}
