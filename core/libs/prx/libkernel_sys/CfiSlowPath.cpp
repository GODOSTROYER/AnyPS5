#include "prx/libkernel_sys/include/AdditionalExports.hpp"
#include "prx/libkernel_sys/CfiSlowPath.hpp"
#include "prx/libc/include/General.hpp"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <utility>

#if defined(__linux__)
#include <dlfcn.h>
#include <link.h>
#elif defined(_WIN32)
#include <atomic>
#endif

namespace {

#if defined(__linux__) || defined(_WIN32)
struct Image {
    bool found = false;
    std::uintptr_t base = 0;
#if defined(__linux__)
    std::string name;
#endif
    CfiSlowPath::LoaderCounts before;
    CfiSlowPath::LoaderCounts after;
};
#endif

#if defined(__linux__)
using CfiSlowPath::PageShift;

struct Search {
    std::uintptr_t page = 0;
    Image image;
};

void ReadCounts(const dl_phdr_info* info, std::size_t size, CfiSlowPath::LoaderCounts& counts) {
    if (size >= offsetof(dl_phdr_info, dlpi_subs) + sizeof(info->dlpi_subs)) counts = {info->dlpi_adds, info->dlpi_subs};
}

int FirstCounts(dl_phdr_info* info, std::size_t size, void* data) {
    ReadCounts(info, size, *static_cast<CfiSlowPath::LoaderCounts*>(data));
    return 1;
}

CfiSlowPath::LoaderCounts Counts() {
    CfiSlowPath::LoaderCounts counts;
    ::dl_iterate_phdr(FirstCounts, &counts);
    return counts;
}

int FindImage(dl_phdr_info* info, std::size_t size, void* data) {
    auto& search = *static_cast<Search*>(data);
    ReadCounts(info, size, search.image.before);
    for (std::uint16_t index = 0; index < info->dlpi_phnum; ++index) {
        const auto& header = info->dlpi_phdr[index];
        if (header.p_type != PT_LOAD || header.p_memsz == 0) continue;
        const auto begin = static_cast<std::uintptr_t>(info->dlpi_addr + header.p_vaddr);
        const auto end = begin + static_cast<std::uintptr_t>(header.p_memsz);
        if (search.page < (begin >> PageShift) || search.page > ((end - 1) >> PageShift)) continue;
        search.image.found = true;
        search.image.base = static_cast<std::uintptr_t>(info->dlpi_addr);
        search.image.name = info->dlpi_name != nullptr ? info->dlpi_name : "";
        return 1;
    }
    return 0;
}

bool OwnedBy(const void* symbol, std::uintptr_t base) {
    Dl_info info{};
    link_map* map = nullptr;
    return ::dladdr1(symbol, &info, reinterpret_cast<void**>(&map), RTLD_DL_LINKMAP) != 0 && map != nullptr && map->l_addr == base;
}

std::uintptr_t ExportedCfiCheck(const Image& image, const char*) {
    void* handle = ::dlopen(image.name.empty() ? nullptr : image.name.c_str(), RTLD_LAZY | RTLD_NOLOAD);
    if (handle == nullptr) return 0;
    std::uintptr_t found = 0;
    for (const char* name : CfiSlowPath::CheckNames) {
        void* symbol = ::dlsym(handle, name);
        if (symbol != nullptr && OwnedBy(symbol, image.base)) {
            found = reinterpret_cast<std::uintptr_t>(symbol);
            break;
        }
    }
    ::dlclose(handle);
    return found;
}

Image Locate(std::uintptr_t address) {
    Search search{address >> PageShift, {}};
    ::dl_iterate_phdr(FindImage, &search);
    search.image.after = search.image.before;
    return std::move(search.image);
}
#elif defined(_WIN32)
using DllNotification = void (NTAPI*)(ULONG, const void*, void*);
using RegisterDllNotification = LONG (NTAPI*)(ULONG, DllNotification, void*, void**);

constexpr ULONG DllLoaded = 1;

class LoaderEvents {
public:
    LoaderEvents() {
        const HMODULE ntdll = ::GetModuleHandleW(L"ntdll.dll");
        const auto registerNotification = reinterpret_cast<RegisterDllNotification>(
            reinterpret_cast<void*>(::GetProcAddress(ntdll, "LdrRegisterDllNotification")));
        if (registerNotification == nullptr) throw std::runtime_error("__cfi_slowpath: ntdll has no LdrRegisterDllNotification");
        void* cookie = nullptr;
        const LONG status = registerNotification(0, Notify, this, &cookie);
        if (status < 0) throw std::runtime_error("__cfi_slowpath: LdrRegisterDllNotification failed with status " + std::to_string(status));
    }

    LoaderEvents(const LoaderEvents&) = delete;
    LoaderEvents& operator=(const LoaderEvents&) = delete;

    std::atomic<unsigned long long> adds{0};
    std::atomic<unsigned long long> subs{0};

private:
    static void NTAPI Notify(ULONG reason, const void*, void* context) {
        auto& events = *static_cast<LoaderEvents*>(context);
        if (reason == DllLoaded) ++events.adds;
        else ++events.subs;
    }
};

LoaderEvents& Events() {
    static auto& events = *new LoaderEvents;
    return events;
}

CfiSlowPath::LoaderCounts Counts() {
    const auto& events = Events();
    return {events.adds.load(), events.subs.load()};
}

std::uintptr_t ExportedCfiCheck(const Image& image, const char* caller) {
    HMODULE module = nullptr;
    if (!::GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, reinterpret_cast<LPCWSTR>(image.base), &module) || module == nullptr) return 0;
    struct Reference {
        HMODULE module;
        ~Reference() { ::FreeLibrary(module); }
    } reference{module};
    if (reinterpret_cast<std::uintptr_t>(module) != image.base) return 0;
    return CfiSlowPath::PeCfiCheck(CfiSlowPath::PeExports(module, caller));
}

Image Locate(std::uintptr_t address) {
    Image image;
    image.before = Counts();
    HMODULE module = nullptr;
    const DWORD flags = GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT;
    image.found = ::GetModuleHandleExW(flags, reinterpret_cast<LPCWSTR>(address), &module) && module != nullptr;
    image.after = Counts();
    if (image.found) image.base = reinterpret_cast<std::uintptr_t>(module);
    return image;
}
#endif

#if defined(__linux__) || defined(_WIN32)
std::uintptr_t CachedCfiCheck(const Image& image, const char* caller) {
    static auto& cache = *new CfiSlowPath::CheckCache;
    if (const auto cached = cache.Find(image.base, image.before, image.after)) return *cached;
    const auto check = ExportedCfiCheck(image, caller);
    cache.Store(image.base, check, image.before, Counts());
    return check;
}

using CfiCheck = int (APS5_VABI*)(std::uint64_t, void*, void*);

void SlowPath(const char* caller, std::uint64_t callSiteTypeId, void* target, void* diagData) {
    const auto address = reinterpret_cast<std::uintptr_t>(target);
    const auto image = Locate(address);
    const auto check = image.found ? CachedCfiCheck(image, caller) : 0;
    switch (CfiSlowPath::Classify(image.found, check, address)) {
    case CfiSlowPath::Region::Invalid: {
        if (diagData != nullptr) {
            __ubsan_handle_cfi_check_fail_nid_postfix(static_cast<Ubsan::CfiCheckFailData*>(diagData), address, 0);
            return;
        }
        char message[128];
        std::snprintf(message, sizeof(message), "%s: CFI: invalid memory region for a check target: %p", caller, target);
        throw std::runtime_error(message);
    }
    case CfiSlowPath::Region::Unchecked:
        return;
    case CfiSlowPath::Region::Checked:
        reinterpret_cast<CfiCheck>(check)(callSiteTypeId, target, diagData);
        return;
    }
}
#endif

}

extern "C" {

void APS5_VABI __cfi_slowpath_nid_postfix(std::uint64_t callSiteTypeId, void* target) {
#if defined(__linux__) || defined(_WIN32)
    SlowPath(__func__, callSiteTypeId, target, nullptr);
#else
    static_cast<void>(callSiteTypeId);
    static_cast<void>(target);
    NotImplemented_nid_no_patch(__func__);
#endif
}

void APS5_VABI __cfi_slowpath_diag_nid_postfix(std::uint64_t callSiteTypeId, void* target, void* diagData) {
#if defined(__linux__) || defined(_WIN32)
    SlowPath(__func__, callSiteTypeId, target, diagData);
#else
    static_cast<void>(callSiteTypeId);
    static_cast<void>(target);
    static_cast<void>(diagData);
    NotImplemented_nid_no_patch(__func__);
#endif
}

}
