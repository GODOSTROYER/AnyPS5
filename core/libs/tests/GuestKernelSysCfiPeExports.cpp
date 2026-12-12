#include "prx/libkernel_sys/CfiSlowPath.hpp"
#include "prx/libkernel_sys/include/AdditionalExports.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

constexpr std::uint32_t ImageSize = 0x3000;
constexpr std::uint32_t NtOffset = 0x80;
constexpr std::uint32_t ExportRva = 0x1000;
constexpr std::uint32_t ExportSize = 0x400;

void Require(bool value, const std::string& message) {
    if (value) return;
    std::fprintf(stdout, "CFI PE exports: %s\n", message.c_str());
    std::fflush(stdout);
    std::abort();
}

template<typename TAction>
bool Throws(TAction action) {
    try {
        action();
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

template<typename TValue>
void Write(std::vector<std::uint8_t>& image, std::uint64_t offset, TValue value) {
    std::memcpy(image.data() + offset, &value, sizeof(value));
}

struct Export {
    std::string name;
    std::uint32_t rva;
};

std::vector<std::uint8_t> Image(const std::vector<Export>& exports, bool withDirectory = true) {
    std::vector<std::uint8_t> image(ImageSize);
    Write<std::uint16_t>(image, 0, 0x5a4d);
    Write<std::uint32_t>(image, 0x3c, NtOffset);
    Write<std::uint32_t>(image, NtOffset, 0x00004550);
    const auto optional = NtOffset + 24;
    Write<std::uint16_t>(image, optional, 0x20b);
    Write<std::uint32_t>(image, optional + 56, ImageSize);
    Write<std::uint32_t>(image, optional + 108, 16);
    if (!withDirectory) return image;
    Write<std::uint32_t>(image, optional + 112, ExportRva);
    Write<std::uint32_t>(image, optional + 116, ExportSize);
    const auto count = static_cast<std::uint32_t>(exports.size());
    const std::uint32_t functions = ExportRva + 40;
    const std::uint32_t names = functions + count * 4;
    const std::uint32_t ordinals = names + count * 4;
    std::uint32_t strings = ordinals + count * 2;
    Write<std::uint32_t>(image, ExportRva + 20, count);
    Write<std::uint32_t>(image, ExportRva + 24, count);
    Write<std::uint32_t>(image, ExportRva + 28, functions);
    Write<std::uint32_t>(image, ExportRva + 32, names);
    Write<std::uint32_t>(image, ExportRva + 36, ordinals);
    for (std::uint32_t index = 0; index < count; ++index) {
        Write<std::uint32_t>(image, functions + index * 4, exports[index].rva);
        Write<std::uint32_t>(image, names + index * 4, strings);
        Write<std::uint16_t>(image, ordinals + index * 2, static_cast<std::uint16_t>(index));
        std::memcpy(image.data() + strings, exports[index].name.c_str(), exports[index].name.size() + 1);
        strings += static_cast<std::uint32_t>(exports[index].name.size() + 1);
    }
    return image;
}

std::uintptr_t At(const std::vector<std::uint8_t>& image, std::uint32_t rva) {
    return reinterpret_cast<std::uintptr_t>(image.data() + rva);
}

void TestNames() {
    const auto image = Image({{"Alpha", 0x2000}, {"__cfi_check", 0x2100}, {"iSB5fJWVqIU#guest", 0x2200}, {"zeta", 0x2300}});
    const CfiSlowPath::PeExports exports(image.data(), image.size(), "test");
    Require(exports.ImageSize() == ImageSize, "SizeOfImage is read from the optional header");
    Require(exports.Find("Alpha") == At(image, 0x2000) && exports.Find("zeta") == At(image, 0x2300), "named exports resolve to base plus RVA");
    Require(exports.Find("__cfi_check") == At(image, 0x2100), "__cfi_check resolves");
    Require(exports.Find("iSB5fJWVqIU#guest") == At(image, 0x2200), "the #guest NID alias resolves");
    Require(exports.Find("Alph") == 0 && exports.Find("Alphab") == 0 && exports.Find("") == 0 && exports.Find("iSB5fJWVqIU") == 0,
        "a name matches only exactly");
    Require(CfiSlowPath::PeCfiCheck(exports) == At(image, 0x2100), "__cfi_check is taken before its NID aliases");
}

void TestAliases() {
    for (const char* name : CfiSlowPath::CheckNames) {
        const auto image = Image({{"Other", 0x2000}, {name, 0x2400}});
        const CfiSlowPath::PeExports exports(image.data(), image.size(), "test");
        Require(CfiSlowPath::PeCfiCheck(exports) == At(image, 0x2400), std::string("an image exporting only ") + name + " is checked through it");
    }
    const auto image = Image({{"iSB5fJWVqIU", 0x2500}, {"iSB5fJWVqIU#guest", 0x2600}});
    Require(CfiSlowPath::PeCfiCheck(CfiSlowPath::PeExports(image.data(), image.size(), "test")) == At(image, 0x2500), "the NID is taken before its #guest form");
}

void TestUnchecked() {
    const auto none = Image({{"Alpha", 0x2000}, {"Beta", 0x2100}});
    Require(CfiSlowPath::PeCfiCheck(CfiSlowPath::PeExports(none.data(), none.size(), "test")) == 0, "an image without __cfi_check is unchecked");
    const auto empty = Image({});
    Require(CfiSlowPath::PeCfiCheck(CfiSlowPath::PeExports(empty.data(), empty.size(), "test")) == 0, "an empty export table is unchecked");
    const auto bare = Image({}, false);
    Require(CfiSlowPath::PeCfiCheck(CfiSlowPath::PeExports(bare.data(), bare.size(), "test")) == 0, "an image without an export directory is unchecked");
    const auto forwarded = Image({{"__cfi_check", ExportRva + 0x300}});
    Require(CfiSlowPath::PeCfiCheck(CfiSlowPath::PeExports(forwarded.data(), forwarded.size(), "test")) == 0, "a forwarded __cfi_check belongs to another image");
    const auto forwardedThenOwn = Image({{"__cfi_check", ExportRva + 0x300}, {"iSB5fJWVqIU", 0x2700}});
    Require(CfiSlowPath::PeCfiCheck(CfiSlowPath::PeExports(forwardedThenOwn.data(), forwardedThenOwn.size(), "test")) == At(forwardedThenOwn, 0x2700),
        "a forwarded __cfi_check is skipped for the image's own alias");
    const auto zero = Image({{"__cfi_check", 0}});
    Require(CfiSlowPath::PeCfiCheck(CfiSlowPath::PeExports(zero.data(), zero.size(), "test")) == 0, "an export with RVA 0 is no address");
}

void TestMalformed() {
    const auto good = Image({{"__cfi_check", 0x2100}});
    auto image = good;
    Write<std::uint16_t>(image, 0, 0);
    Require(Throws([&] { CfiSlowPath::PeExports(image.data(), image.size(), "test"); }), "an image without MZ throws");
    image = good;
    Write<std::uint32_t>(image, 0x3c, 0xff0);
    Require(Throws([&] { CfiSlowPath::PeExports(image.data(), image.size(), "test"); }), "a redirected header without a PE signature throws");
    image = good;
    Write<std::uint32_t>(image, NtOffset, 0);
    Require(Throws([&] { CfiSlowPath::PeExports(image.data(), image.size(), "test"); }), "an image without the PE signature throws");
    image = good;
    Write<std::uint16_t>(image, NtOffset + 24, 0x10b);
    Require(Throws([&] { CfiSlowPath::PeExports(image.data(), image.size(), "test"); }), "a PE32 image throws");
    image = good;
    Write<std::uint32_t>(image, NtOffset + 24 + 112, ImageSize - 8);
    Require(Throws([&] { CfiSlowPath::PeExports(image.data(), image.size(), "test"); }), "an export directory past the image throws");
    image = good;
    Write<std::uint32_t>(image, ExportRva + 24, 0x10000);
    Require(Throws([&] { CfiSlowPath::PeExports(image.data(), image.size(), "test"); }), "a name table past the image throws");
    image = good;
    Write<std::uint16_t>(image, ExportRva + 40 + 4 + 4, 5);
    Require(Throws([&] { CfiSlowPath::PeCfiCheck(CfiSlowPath::PeExports(image.data(), image.size(), "test")); }), "a name ordinal past the function table throws");
    image = good;
    Write<std::uint32_t>(image, ExportRva + 40, ImageSize);
    Require(Throws([&] { CfiSlowPath::PeCfiCheck(CfiSlowPath::PeExports(image.data(), image.size(), "test")); }), "a function RVA past the image throws");
}

void TestLargeHeaders() {
    auto image = Image({{"__cfi_check", 0x2100}});
    constexpr std::uint32_t movedNt = 0x1800;
    constexpr std::uint32_t headerSize = 24 + 112 + 8;
    std::memcpy(image.data() + movedNt, image.data() + NtOffset, headerSize);
    Write<std::uint32_t>(image, 0x3c, movedNt);
    const CfiSlowPath::PeExports exports(image.data(), image.size(), "test");
    Require(CfiSlowPath::PeCfiCheck(exports) == At(image, 0x2100), "a valid PE header beyond the first page resolves its CFI export");
    Require(Throws([&] { CfiSlowPath::PeExports(image.data(), movedNt + headerSize - 1, "test"); }),
        "a truncated large header throws");
    Write<std::uint32_t>(image, 0x3c, 0xfffffff0);
    Require(Throws([&] { CfiSlowPath::PeExports(image.data(), image.size(), "test"); }),
        "a PE header outside the mapped image throws");
    Require(Throws([&] { CfiSlowPath::PeExports(image.data(), 0, "test"); }), "an empty image span throws");
    Require(Throws([&] { CfiSlowPath::PeExports(image.data(), 1, "test"); }), "a truncated DOS header throws");
    image = Image({{"__cfi_check", 0x2100}});
    Write<std::uint32_t>(image, NtOffset + 24 + 56, ImageSize + 1);
    Require(Throws([&] { CfiSlowPath::PeExports(image.data(), image.size(), "test"); }),
        "a declared image size beyond the mapped span throws");
}

void TestClassify() {
    using CfiSlowPath::Region;
    constexpr std::uintptr_t check = 0x7000'0000'5010;
    Require(CfiSlowPath::Classify(false, 0, check) == Region::Invalid, "an address in no image is invalid");
    Require(CfiSlowPath::Classify(false, check, check) == Region::Invalid, "an address in no image is invalid whatever the check");
    Require(CfiSlowPath::Classify(true, 0, 0x1234) == Region::Unchecked, "an image without __cfi_check is unchecked");
    Require(CfiSlowPath::Classify(true, check, check) == Region::Checked, "__cfi_check's own address is checked");
    Require(CfiSlowPath::Classify(true, check, 0x7000'0000'5000) == Region::Checked, "an address on __cfi_check's page below it is checked");
    Require(CfiSlowPath::Classify(true, check, 0x7000'0000'4fff) == Region::Invalid, "the page below __cfi_check is invalid");
    Require(CfiSlowPath::Classify(true, check, check + 0x100000) == Region::Checked, "addresses above __cfi_check are checked");
}

void TestCache() {
    using Cached = std::optional<std::uintptr_t>;
    using Counts = CfiSlowPath::LoaderCounts;
    constexpr Counts start{0, 0};
    constexpr Counts loaded{1, 0};
    constexpr Counts unloaded{1, 1};
    constexpr Counts replaced{2, 2};
    CfiSlowPath::CheckCache cache;
    Require(!cache.Find(0x10000, start, start), "an empty cache holds no image");
    cache.Store(0x10000, 0x11000, start, start);
    cache.Store(0x20000, 0, start, start);
    Require(cache.Find(0x10000, start, start) == Cached(0x11000), "a stored __cfi_check is found by its image base");
    Require(cache.Find(0x20000, start, start) == Cached(0), "an image without __cfi_check is cached as unchecked");
    Require(!cache.Find(0x30000, start, start), "another image is not cached");
    Require(!cache.Find(0x10000, loaded, loaded), "a load clears the cache");
    Require(!cache.Find(0x20000, loaded, loaded), "the clear drops every image");
    cache.Store(0x10000, 0x11000, loaded, loaded);
    Require(cache.Find(0x10000, loaded, loaded) == Cached(0x11000), "a check found under the current counts is stored");
    Require(!cache.Find(0x10000, unloaded, unloaded), "an unload clears the cache");
    cache.Store(0x10000, 0x12000, loaded, loaded);
    Require(!cache.Find(0x10000, unloaded, unloaded), "a check found before a later load or unload is not stored");

    cache.Store(0x10000, 0x13000, unloaded, unloaded);
    Require(cache.Find(0x10000, unloaded, unloaded) == Cached(0x13000), "a check stored under the current counts is found");
    Require(!cache.Find(0x10000, unloaded, replaced), "a lookup during which the counts changed gets no cached hit");
    Require(!cache.Find(0x10000, replaced, replaced), "a change seen after a lookup clears the cache");
    cache.Store(0x10000, 0x14000, unloaded, replaced);
    Require(!cache.Find(0x10000, replaced, replaced), "a check found while the counts changed is not stored");
    cache.Store(0x10000, 0x14000, replaced, replaced);
    Require(cache.Find(0x10000, replaced, replaced) == Cached(0x14000), "a check found under unchanged counts is stored");
    Require(!cache.Find(0x10000, unloaded, replaced), "a lookup that began under the earlier counts gets no cached hit");
    Require(cache.Find(0x10000, replaced, replaced) == Cached(0x14000), "a lookup that saw no change does not clear the cache");
}

#ifdef _WIN32
template<typename TValue>
TValue* Symbol(HMODULE module, const char* name) {
    auto* symbol = reinterpret_cast<TValue*>(reinterpret_cast<void*>(GetProcAddress(module, name)));
    Require(symbol != nullptr, std::string("fixture symbol ") + name);
    return symbol;
}

struct Fixture {
    HMODULE module = nullptr;
    std::uint64_t* calls = nullptr;
    std::uint64_t* id = nullptr;
    void** target = nullptr;
    void** diag = nullptr;
    unsigned char* data = nullptr;
    std::uintptr_t check = 0;
};

Fixture Open(const char* path) {
    Fixture fixture;
    fixture.module = LoadLibraryA(path);
    Require(fixture.module != nullptr, std::string("the fixture loads: ") + path + " (Windows loader error " + std::to_string(GetLastError()) + ")");
    fixture.calls = Symbol<std::uint64_t>(fixture.module, "CfiFixtureCalls_nid_no_patch");
    fixture.id = Symbol<std::uint64_t>(fixture.module, "CfiFixtureId_nid_no_patch");
    fixture.target = Symbol<void*>(fixture.module, "CfiFixtureTarget_nid_no_patch");
    fixture.diag = Symbol<void*>(fixture.module, "CfiFixtureDiag_nid_no_patch");
    fixture.data = Symbol<unsigned char>(fixture.module, "CfiFixtureData_nid_no_patch");
    fixture.check = reinterpret_cast<std::uintptr_t>(GetProcAddress(fixture.module, "__cfi_check"));
    Require(fixture.check != 0, "the fixture exports __cfi_check");
    return fixture;
}

void TestFixture(const char* path) {
    auto fixture = Open(path);
    Require(CfiSlowPath::PeCfiCheck(CfiSlowPath::PeExports(fixture.module, "test")) == fixture.check, "the export table reader finds the fixture's __cfi_check");
    Require((reinterpret_cast<std::uintptr_t>(fixture.data) >> CfiSlowPath::PageShift) > (fixture.check >> CfiSlowPath::PageShift),
        "the fixture's data lies above __cfi_check");
    for (std::uint64_t round = 1; round <= 2; ++round) {
        __cfi_slowpath_nid_postfix(0x1122334455667700ull + round, fixture.data);
        Require(*fixture.calls == round && *fixture.id == 0x1122334455667700ull + round && *fixture.target == fixture.data && *fixture.diag == nullptr,
            "a target in a module with __cfi_check calls it with the call site type id and the target, cached or not");
    }
    int marker = 0;
    __cfi_slowpath_diag_nid_postfix(7, fixture.data + 1, &marker);
    Require(*fixture.calls == 3 && *fixture.id == 7 && *fixture.target == fixture.data + 1 && *fixture.diag == &marker,
        "__cfi_slowpath_diag passes its diagnostic data to __cfi_check");
    auto* header = reinterpret_cast<void*>(fixture.module);
    Require(Throws([&] { __cfi_slowpath_nid_postfix(1, header); }), "a target below __cfi_check's page is an invalid region");
    Require(*fixture.calls == 3, "__cfi_check is not called for an invalid region");

    auto* data = fixture.data;
    Require(FreeLibrary(fixture.module) != 0, "the fixture unloads");
    Require(Throws([&] { __cfi_slowpath_nid_postfix(11, data); }), "a target in an unloaded module is an invalid region");

    auto reloaded = Open(path);
    __cfi_slowpath_nid_postfix(13, reloaded.data);
    Require(*reloaded.calls == 1 && *reloaded.id == 13 && *reloaded.target == reloaded.data, "a reloaded module is checked through its own __cfi_check");
    Require(FreeLibrary(reloaded.module) != 0, "the reloaded fixture unloads");
}

void TestLoadedImages() {
    const HMODULE kernel = GetModuleHandleW(L"kernel32.dll");
    Require(kernel != nullptr, "kernel32 is loaded");
    const CfiSlowPath::PeExports exports(kernel, "test");
    const auto base = reinterpret_cast<std::uintptr_t>(kernel);
    for (const char* name : {"GetModuleHandleExW", "VirtualQuery", "VirtualAlloc", "CreateFileW", "Sleep", "LoadLibraryExW"}) {
        const auto found = exports.Find(name);
        const auto loader = reinterpret_cast<std::uintptr_t>(GetProcAddress(kernel, name));
        Require(loader != 0, std::string("GetProcAddress finds ") + name);
        const bool forwarded = loader < base || loader - base >= exports.ImageSize();
        Require(found == (forwarded ? 0 : loader), std::string("the export table reader agrees with GetProcAddress for ") + name);
    }
    Require(CfiSlowPath::PeCfiCheck(exports) == 0, "kernel32 has no __cfi_check");
    const CfiSlowPath::PeExports program(GetModuleHandleW(nullptr), "test");
    Require(CfiSlowPath::PeCfiCheck(program) == 0, "the test program has no __cfi_check");

    __cfi_slowpath_nid_postfix(1, reinterpret_cast<void*>(&VirtualQuery));
    __cfi_slowpath_diag_nid_postfix(1, reinterpret_cast<void*>(&VirtualQuery), nullptr);
    __cfi_slowpath_nid_postfix(1, reinterpret_cast<void*>(&Require));
    __cfi_slowpath_nid_postfix(1, reinterpret_cast<void*>(kernel));

    void* memory = VirtualAlloc(nullptr, 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    Require(memory != nullptr, "VirtualAlloc");
    Require(Throws([&] { __cfi_slowpath_nid_postfix(2, memory); }), "a target outside every image is an invalid region");
    Require(Throws([&] { __cfi_slowpath_diag_nid_postfix(2, memory, nullptr); }), "__cfi_slowpath_diag without data traps outside every image");
    VirtualFree(memory, 0, MEM_RELEASE);
}
#endif

}

int main(int argc, char** argv) {
#ifdef _WIN32
    Require(argc == 2, "usage: guest_kernel_sys_cfi_pe_exports_tests <fixture>");
#else
    Require(argc == 1, "usage: guest_kernel_sys_cfi_pe_exports_tests");
    static_cast<void>(argv);
#endif
    TestNames();
    TestAliases();
    TestUnchecked();
    TestMalformed();
    TestLargeHeaders();
    TestClassify();
    TestCache();
#ifdef _WIN32
    TestLoadedImages();
    TestFixture(argv[1]);
#endif
    std::printf("CFI PE export tests passed\n");
    return 0;
}
