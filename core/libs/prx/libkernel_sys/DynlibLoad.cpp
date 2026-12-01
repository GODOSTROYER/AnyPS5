#include "prx/libkernel_sys/include/DynlibLoad.hpp"
#include "prx/libc/include/General.hpp"
#include "prx/libc/include/GuestErrno.hpp"
#include "prx/libkernel/Module/ModuleLoader.hpp"

#include <cerrno>
#include <cstdint>
#include <string>

namespace {

constexpr int GuestEsrch = 3;
constexpr int GuestEnoent = 2;
constexpr int GuestEfault = 14;
constexpr int GuestEinval = 22;
constexpr std::uint32_t AcceptedFlags = 0x00070000;
constexpr std::size_t PathCapacity = 1024;

int Fail(int error) {
    *__error_nid_postfix() = error;
    return -1;
}

}

extern "C" {

int APS5_VABI __sys_dynlib_load_prx_nid_postfix(const char* path, std::uint32_t flags, std::int32_t* handle, void* reserved) {
    static_cast<void>(reserved);
    if ((flags & ~AcceptedFlags) != 0) return Fail(GuestEinval);
    if (flags != 0) NotImplemented_nid_no_patch(__func__);
#ifdef __APPLE__
    NotImplemented_nid_no_patch(__func__);
#endif
    std::string copied;
    if (const int error = CopyGuestString_nid_no_patch(path, PathCapacity, copied)) return Fail(error);
    const std::int32_t id = LoadModuleWithoutStart_nid_no_patch(copied);
    if (id < 0) return Fail(GuestEnoent);
    const int saved = errno;
    const bool stored = GuestCopyOut_nid_no_patch(handle, &id, sizeof(id));
    errno = saved;
    if (!stored) {
        if (ReleaseModuleReference_nid_no_patch(id) != 0) NotImplemented_nid_no_patch(__func__);
        return Fail(GuestEfault);
    }
    return 0;
}

int APS5_VABI __sys_dynlib_unload_prx_nid_postfix(std::int32_t handle, std::uint64_t args, const void* argp) {
    static_cast<void>(args);
    static_cast<void>(argp);
    const int result = ReleaseModuleReference_nid_no_patch(handle);
    if (result == 1) NotImplemented_nid_no_patch(__func__);
    if (result != 0) return Fail(GuestEsrch);
    return 0;
}

}
