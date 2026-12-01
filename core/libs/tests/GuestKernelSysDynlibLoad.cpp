#include "prx/libkernel_sys/libkernel_sys.hpp"
#include "prx/libkernel/include/Api.hpp"
#include "prx/libc/include/GuestErrno.hpp"

#include <dlfcn.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <sys/mman.h>
#include <unistd.h>

namespace {

void Require(bool condition, const char* what) {
    if (condition) return;
    std::fprintf(stderr, "failed: %s\n", what);
    std::abort();
}

int Error() {
    return *__error_nid_postfix();
}

std::string host;

bool Resident() {
    void* native = ::dlopen(host.c_str(), RTLD_NOW | RTLD_NOLOAD);
    if (!native) return false;
    ::dlclose(native);
    return true;
}

int Starts() {
    void* native = ::dlopen(host.c_str(), RTLD_NOW | RTLD_NOLOAD);
    Require(native != nullptr, "fixture is resident");
    const auto starts = reinterpret_cast<int (*)()>(::dlsym(native, "GuestDynlibLoadStarts"));
    Require(starts != nullptr, "fixture start counter");
    const int count = starts();
    ::dlclose(native);
    return count;
}

bool Throws(std::uint32_t flags, const std::string& path) {
    std::int32_t id = -1;
    try {
        __sys_dynlib_load_prx_nid_postfix(path.c_str(), flags, &id, nullptr);
    } catch (const std::runtime_error& error) {
        return std::strstr(error.what(), "__sys_dynlib_load_prx") != nullptr && id == -1;
    }
    return false;
}

}

int main(int argc, char** argv) {
    Require(argc == 2, "fixture path argument");
    const std::string path = argv[1];
    host = std::filesystem::absolute(path).string();
    Require(!Resident(), "fixture starts unloaded");

    std::int32_t id = -1;
    Require(__sys_dynlib_load_prx_nid_postfix(path.c_str(), 0, &id, nullptr) == 0 && id > 0, "load without start");
    Require(Resident() && Starts() == 0, "loaded module is not started");
    std::int32_t again = -1;
    Require(__sys_dynlib_load_prx_nid_postfix(path.c_str(), 0, &again, nullptr) == 0 && again == id, "reload returns the same id");
    Require(Starts() == 0, "reload does not start");

    int started = -1;
    const KernelModule handle = sceKernelLoadStartModule(path.c_str(), 0, nullptr, 0, nullptr, &started);
    Require(handle > 0 && handle != id && started == 7 && Starts() == 1, "load start runs the deferred start");
    *__error_nid_postfix() = 0;
    Require(__sys_dynlib_unload_prx_nid_postfix(handle, 0, nullptr) == -1 && Error() == 3 && Resident(), "a later handle of a module is not its id");
    Require(sceKernelStopUnloadModule(handle, 0, nullptr, 0, nullptr, nullptr) == 0, "stop unload");

    Require(__sys_dynlib_unload_prx_nid_postfix(id, 0, nullptr) == 0 && !Resident(), "a reload adds no reference");
    *__error_nid_postfix() = 0;
    Require(__sys_dynlib_unload_prx_nid_postfix(id, 0, nullptr) == -1 && Error() == 3, "unloaded id is ESRCH");

    started = -1;
    const KernelModule first = sceKernelLoadStartModule(path.c_str(), 0, nullptr, 0, nullptr, &started);
    Require(first > 0 && started == 7 && Starts() == 1, "load start of an unloaded module");
    id = -1;
    Require(__sys_dynlib_load_prx_nid_postfix(path.c_str(), 0, &id, nullptr) == 0 && id == first && Starts() == 1, "load of a started module returns its id");
    Require(__sys_dynlib_unload_prx_nid_postfix(id, 0, nullptr) == 0 && !Resident(), "load of a started module adds no reference");

    id = -1;
    Require(__sys_dynlib_load_prx_nid_postfix(path.c_str(), 0, &id, nullptr) == 0 && id > 0, "load again");
    *__error_nid_postfix() = 0;
    Require(__sys_dynlib_load_prx_nid_postfix(path.c_str(), 0, nullptr, nullptr) == -1 && Error() == 14 && !Resident(),
            "EFAULT on a loaded module drops a reference although the load added none");
    *__error_nid_postfix() = 0;
    Require(__sys_dynlib_unload_prx_nid_postfix(0x7fffffff, 0, nullptr) == -1 && Error() == 3, "unknown id is ESRCH");
    *__error_nid_postfix() = 0;
    Require(__sys_dynlib_unload_prx_nid_postfix(-1, 0, nullptr) == -1 && Error() == 3, "negative id is ESRCH");

    for (const std::uint32_t flags : {0x1u, 0x8000u, 0x80000u, 0x80000000u}) {
        id = -1;
        *__error_nid_postfix() = 0;
        Require(__sys_dynlib_load_prx_nid_postfix(path.c_str(), flags, &id, nullptr) == -1 && Error() == 22 && id == -1, "unknown flag is EINVAL");
    }
    for (const std::uint32_t flags : {0x10000u, 0x20000u, 0x40000u})
        Require(Throws(flags, path), "unmodelled flag throws");
    Require(!Resident(), "rejected flags do not load");

    *__error_nid_postfix() = 0;
    Require(__sys_dynlib_load_prx_nid_postfix(nullptr, 0, &id, nullptr) == -1 && Error() == 14, "null path is EFAULT");
    const auto page = static_cast<std::size_t>(::sysconf(_SC_PAGESIZE));
    auto* pages = static_cast<char*>(::mmap(nullptr, 2 * page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0));
    Require(pages != MAP_FAILED && ::mprotect(pages + page, page, PROT_NONE) == 0, "guard page");
    std::memset(pages, 'a', page);
    *__error_nid_postfix() = 0;
    Require(__sys_dynlib_load_prx_nid_postfix(pages + page - 4, 0, &id, nullptr) == -1 && Error() == 14, "path into an unreadable page is EFAULT");
    *__error_nid_postfix() = 0;
    Require(__sys_dynlib_load_prx_nid_postfix(pages, 0, &id, nullptr) == -1 && Error() == 63, "path without a terminator in 1024 bytes is ENAMETOOLONG");
    *__error_nid_postfix() = 0;
    const std::string missing = path + ".missing";
    Require(__sys_dynlib_load_prx_nid_postfix(missing.c_str(), 0, &id, nullptr) == -1 && Error() == 2, "missing module is ENOENT");
    *__error_nid_postfix() = 0;
    Require(__sys_dynlib_load_prx_nid_postfix(path.c_str(), 0, nullptr, nullptr) == -1 && Error() == 14, "null handle is EFAULT");
    Require(!Resident(), "EFAULT on the handle releases the module");
    *__error_nid_postfix() = 0;
    Require(__sys_dynlib_load_prx_nid_postfix(path.c_str(), 0, reinterpret_cast<std::int32_t*>(pages + page), nullptr) == -1 && Error() == 14,
            "unwritable handle is EFAULT");
    Require(!Resident(), "unwritable handle releases the module");
    ::munmap(pages, 2 * page);
    std::puts("dynlib load and unload follow the syscall");
    return 0;
}
