#include "prx/libkernel_sys/include/DynlibInfo.hpp"
#include "prx/libkernel_sys/include/AdditionalExports.hpp"
#include "prx/libkernel/include/Api.hpp"
#include "prx/libkernel/KernelErrors.hpp"
#include "prx/libc/include/Api.hpp"
#include "prx/libc/include/General.hpp"
#include "SceTypes.hpp"

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>

extern "C" int GetModuleInfoExByHandle_nid_no_patch(KernelModule handle, ModuleInfoEx* info);

namespace {

constexpr int GuestEperm = 1;
constexpr int GuestEsrch = 3;
constexpr int GuestEfault = 14;
constexpr int GuestEinval = 22;

constexpr std::uint8_t MemberInit = 1;
constexpr std::uint8_t MemberFini = 2;
constexpr std::uint8_t MemberEhFrameHeader = 3;
constexpr std::uint8_t MemberEhFrame = 4;
constexpr std::uint8_t MemberTlsImage = 7;
constexpr std::uint8_t MemberModuleParam = 8;

int Fail(int error) {
    *__error_nid_postfix() = error;
    return -1;
}

int FailFromSce(int status) {
    if (status == 0) return 0;
    return Fail(status - SceKernelError(0));
}

}

extern "C" {

int APS5_VABI __sys_dl_get_info_nid_postfix(int, KernelModule, void**) {
    return Fail(GuestEperm);
}

int APS5_VABI __sys_dl_get_list_nid_postfix(int, KernelModule*, int, int*) {
    return Fail(GuestEperm);
}

int APS5_VABI __sys_dl_get_metadata_nid_postfix(int, KernelModule, void*, int, int*) {
    return Fail(GuestEperm);
}

int APS5_VABI __sys_dynlib_get_info2_nid_postfix(KernelModule handle, ModuleInfo* info) {
    return FailFromSce(sceKernelGetModuleInfo2(handle, info));
}

int APS5_VABI __sys_dynlib_get_list2_nid_postfix(KernelModule* handles, std::size_t count, std::size_t* actual) {
    return FailFromSce(sceKernelGetModuleList2(handles, count, actual));
}

int APS5_VABI __sys_dynlib_get_info_for_libdbg_nid_postfix(KernelModule, void*) {
    if (GuestIsDevelopmentMode_nid_no_patch() == 0) return Fail(GuestEperm);
    NotImplemented_nid_no_patch(__func__);
}

int APS5_VABI __sys_dynlib_get_list_for_libdbg_nid_postfix(KernelModule*, std::size_t, std::size_t*) {
    if (GuestIsDevelopmentMode_nid_no_patch() == 0) return Fail(GuestEperm);
    NotImplemented_nid_no_patch(__func__);
}

int APS5_VABI dynlib_get_obj_member_nid_postfix(KernelModule handle, std::uint64_t member, void** value) {
    ModuleInfoEx info{};
    info.st_size = sizeof(info);
    const int status = GetModuleInfoExByHandle_nid_no_patch(handle, &info);
    if (status == SCE_KERNEL_ERROR_ESRCH) return Fail(GuestEsrch);
    if (status != 0) throw std::runtime_error("dynlib_get_obj_member: module lookup failed with " + std::to_string(status));
    std::uint64_t address = 0;
    switch (static_cast<std::uint8_t>(member)) {
#if defined(_WIN32) || defined(__APPLE__)
    case MemberInit:
    case MemberFini:
    case MemberTlsImage:
        NotImplemented_nid_no_patch(__func__);
#else
    case MemberInit: address = info.init_proc_addr; break;
    case MemberFini: address = info.fini_proc_addr; break;
    case MemberTlsImage: address = info.tls_init_addr; break;
#endif
    case MemberEhFrameHeader: address = info.eh_frame_hdr_addr; break;
    case MemberEhFrame: address = info.eh_frame_addr; break;
    case MemberModuleParam: NotImplemented_nid_no_patch(__func__);
    default: return Fail(GuestEinval);
    }
    void* const result = reinterpret_cast<void*>(static_cast<std::uintptr_t>(address));
    if (!GuestCopyOut_nid_no_patch(value, &result, sizeof(result))) return Fail(GuestEfault);
    return 0;
}

}
