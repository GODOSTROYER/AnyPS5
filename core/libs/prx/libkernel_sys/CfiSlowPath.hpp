#ifndef CORE_LIBS_PRX_LIBKERNEL_SYS_CFISLOWPATH_HPP
#define CORE_LIBS_PRX_LIBKERNEL_SYS_CFISLOWPATH_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <map>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#endif

namespace CfiSlowPath {

constexpr std::uintptr_t PageShift = 12;
constexpr std::array<const char*, 4> CheckNames{"__cfi_check", "iSB5fJWVqIU", "__cfi_check#guest", "iSB5fJWVqIU#guest"};

enum class Region { Invalid, Unchecked, Checked };

inline Region Classify(bool found, std::uintptr_t check, std::uintptr_t address) {
    if (!found || (check != 0 && (address >> PageShift) < (check >> PageShift))) return Region::Invalid;
    return check == 0 ? Region::Unchecked : Region::Checked;
}

struct LoaderCounts {
    unsigned long long adds = 0;
    unsigned long long subs = 0;

    bool operator==(const LoaderCounts&) const = default;
};

class CheckCache {
public:
    std::optional<std::uintptr_t> Find(std::uintptr_t base, LoaderCounts before, LoaderCounts after) {
        std::lock_guard lock(mutex);
        if (after != counts) {
            checks.clear();
            counts = after;
        }
        if (before != after) return std::nullopt;
        const auto cached = checks.find(base);
        if (cached == checks.end()) return std::nullopt;
        return cached->second;
    }

    void Store(std::uintptr_t base, std::uintptr_t check, LoaderCounts before, LoaderCounts after) {
        std::lock_guard lock(mutex);
        if (before == after && after == counts) checks.emplace(base, check);
    }

private:
    std::mutex mutex;
    std::map<std::uintptr_t, std::uintptr_t> checks;
    LoaderCounts counts;
};

namespace Pe {

constexpr std::uint64_t HeaderPage = 0x1000;
constexpr std::uint16_t DosMagic = 0x5a4d;
constexpr std::uint32_t DosNewHeader = 0x3c;
constexpr std::uint32_t NtSignature = 0x00004550;
constexpr std::uint32_t OptionalHeader = 24;
constexpr std::uint16_t OptionalMagic64 = 0x20b;
constexpr std::uint32_t SizeOfImage = 56;
constexpr std::uint32_t RvaCount = 108;
constexpr std::uint32_t Directories = 112;
constexpr std::uint32_t ExportFunctionCount = 20;
constexpr std::uint32_t ExportNameCount = 24;
constexpr std::uint32_t ExportFunctions = 28;
constexpr std::uint32_t ExportNames = 32;
constexpr std::uint32_t ExportOrdinals = 36;
constexpr std::uint32_t ExportDirectorySize = 40;

#ifdef _WIN32
static_assert(offsetof(IMAGE_DOS_HEADER, e_lfanew) == DosNewHeader);
static_assert(offsetof(IMAGE_NT_HEADERS64, OptionalHeader) == OptionalHeader);
static_assert(offsetof(IMAGE_OPTIONAL_HEADER64, SizeOfImage) == SizeOfImage);
static_assert(offsetof(IMAGE_OPTIONAL_HEADER64, NumberOfRvaAndSizes) == RvaCount);
static_assert(offsetof(IMAGE_OPTIONAL_HEADER64, DataDirectory) == Directories);
static_assert(offsetof(IMAGE_EXPORT_DIRECTORY, NumberOfFunctions) == ExportFunctionCount);
static_assert(offsetof(IMAGE_EXPORT_DIRECTORY, NumberOfNames) == ExportNameCount);
static_assert(offsetof(IMAGE_EXPORT_DIRECTORY, AddressOfFunctions) == ExportFunctions);
static_assert(offsetof(IMAGE_EXPORT_DIRECTORY, AddressOfNames) == ExportNames);
static_assert(offsetof(IMAGE_EXPORT_DIRECTORY, AddressOfNameOrdinals) == ExportOrdinals);
static_assert(sizeof(IMAGE_EXPORT_DIRECTORY) == ExportDirectorySize);
static_assert(IMAGE_DOS_SIGNATURE == DosMagic && IMAGE_NT_SIGNATURE == NtSignature && IMAGE_NT_OPTIONAL_HDR64_MAGIC == OptionalMagic64);
#endif

}

class PeExports {
public:
    PeExports(const void* image, std::uint64_t mappedSize, const char* caller)
        : base(static_cast<const std::uint8_t*>(image)), caller(caller), size(mappedSize) {
        if (image == nullptr) Fail("null PE image");
        if (Read<std::uint16_t>(0) != Pe::DosMagic) Fail("image without a DOS header");
        const std::uint64_t nt = Read<std::uint32_t>(Pe::DosNewHeader);
        const std::uint64_t optional = nt + Pe::OptionalHeader;
        Require(nt, Pe::OptionalHeader + Pe::Directories + 8);
        if (Read<std::uint32_t>(nt) != Pe::NtSignature) Fail("image without an NT header");
        if (Read<std::uint16_t>(optional) != Pe::OptionalMagic64) Fail("image without a PE32+ optional header");
        const auto declaredSize = Read<std::uint32_t>(optional + Pe::SizeOfImage);
        if (declaredSize < Pe::HeaderPage || declaredSize > mappedSize) Fail("invalid PE image size");
        size = declaredSize;
        Require(nt, Pe::OptionalHeader + Pe::Directories + 8);
        if (Read<std::uint32_t>(optional + Pe::RvaCount) == 0) return;
        directory = Read<std::uint32_t>(optional + Pe::Directories);
        directorySize = Read<std::uint32_t>(optional + Pe::Directories + 4);
        if (directory == 0 || directorySize == 0) return;
        Require(directory, Pe::ExportDirectorySize);
        functionCount = Read<std::uint32_t>(directory + Pe::ExportFunctionCount);
        nameCount = Read<std::uint32_t>(directory + Pe::ExportNameCount);
        functions = Read<std::uint32_t>(directory + Pe::ExportFunctions);
        names = Read<std::uint32_t>(directory + Pe::ExportNames);
        ordinals = Read<std::uint32_t>(directory + Pe::ExportOrdinals);
        Require(functions, functionCount * 4);
        Require(names, nameCount * 4);
        Require(ordinals, nameCount * 2);
    }

#ifdef _WIN32
    PeExports(HMODULE image, const char* caller) : PeExports(image, MappedSize(image, caller), caller) {}
#endif

    std::uintptr_t Find(const char* name) const {
        std::uint64_t low = 0;
        std::uint64_t high = nameCount;
        while (low < high) {
            const auto middle = low + (high - low) / 2;
            const int order = Compare(Read<std::uint32_t>(names + middle * 4), name);
            if (order < 0) low = middle + 1;
            else if (order > 0) high = middle;
            else return Address(Read<std::uint16_t>(ordinals + middle * 2));
        }
        return 0;
    }

    std::uint64_t ImageSize() const {
        return size;
    }

private:
#ifdef _WIN32
    static std::uint64_t MappedSize(HMODULE image, const char* caller) {
        MODULEINFO information{};
        if (!::K32GetModuleInformation(::GetCurrentProcess(), image, &information, sizeof(information)))
            throw std::runtime_error(std::string(caller) + ": cannot read PE module size");
        return information.SizeOfImage;
    }
#endif

    [[noreturn]] void Fail(const char* reason) const {
        throw std::runtime_error(std::string(caller) + ": " + reason);
    }

    void Require(std::uint64_t rva, std::uint64_t length) const {
        if (rva > size || length > size - rva) Fail("PE export table outside the image");
    }

    template<typename TValue>
    TValue Read(std::uint64_t rva) const {
        Require(rva, sizeof(TValue));
        TValue value;
        std::memcpy(&value, base + rva, sizeof(value));
        return value;
    }

    int Compare(std::uint64_t rva, const char* name) const {
        for (std::size_t index = 0;; ++index) {
            Require(rva + index, 1);
            const auto exported = base[rva + index];
            const auto wanted = static_cast<unsigned char>(name[index]);
            if (exported != wanted) return exported < wanted ? -1 : 1;
            if (wanted == 0) return 0;
        }
    }

    std::uintptr_t Address(std::uint64_t ordinal) const {
        if (ordinal >= functionCount) Fail("PE export name with an ordinal outside the function table");
        const std::uint64_t rva = Read<std::uint32_t>(functions + ordinal * 4);
        if (rva == 0 || (rva >= directory && rva - directory < directorySize)) return 0;
        Require(rva, 1);
        return reinterpret_cast<std::uintptr_t>(base + rva);
    }

    const std::uint8_t* base;
    const char* caller;
    std::uint64_t size = 0;
    std::uint64_t directory = 0;
    std::uint64_t directorySize = 0;
    std::uint64_t functionCount = 0;
    std::uint64_t nameCount = 0;
    std::uint64_t functions = 0;
    std::uint64_t names = 0;
    std::uint64_t ordinals = 0;
};

inline std::uintptr_t PeCfiCheck(const PeExports& exports) {
    for (const char* name : CheckNames) {
        if (const auto check = exports.Find(name)) return check;
    }
    return 0;
}

}

#endif
