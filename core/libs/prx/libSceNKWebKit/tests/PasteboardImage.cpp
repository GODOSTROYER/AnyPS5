#include "prx/libSceNKWebKit/libSceNKWebKit.hpp"
#include "prx/libSceNKWebKit/include/PasteboardImageExports.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <utility>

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
    TestInvalid();
    return 0;
}
