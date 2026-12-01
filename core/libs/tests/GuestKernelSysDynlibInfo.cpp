#include "prx/libkernel_sys/libkernel_sys.hpp"
#include "prx/libkernel/include/Api.hpp"
#include "prx/libc/include/GuestErrno.hpp"
#include "SceTypes.hpp"
#include "prx/libkernel/KernelErrors.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static void Require(bool value) { if (!value) std::abort(); }

static void RequireErrno(int result, int error) {
    Require(result == -1 && *__error_nid_postfix() == error);
}

static std::vector<KernelModule> List(int (APS5_VABI* list)(KernelModule*, std::size_t, std::size_t*)) {
    std::vector<KernelModule> handles(256, -1);
    std::size_t count = 0;
    Require(list(handles.data(), handles.size(), &count) == 0);
    Require(count > 0 && count < handles.size());
    handles.resize(count);
    return handles;
}

static void CheckList2() {
    const auto title = List(__sys_dynlib_get_list2_nid_postfix);
    Require(title == List(sceKernelGetModuleList2));
    std::vector<KernelModule> shorter(title.size(), -1);
    std::size_t untouched = 99;
    RequireErrno(__sys_dynlib_get_list2_nid_postfix(shorter.data(), title.size() - 1, &untouched), 12);
    Require(untouched == 99);
    RequireErrno(__sys_dynlib_get_list2_nid_postfix(nullptr, title.size(), &untouched), 14);
    RequireErrno(__sys_dynlib_get_list2_nid_postfix(shorter.data(), shorter.size(), nullptr), 14);
}

static void CheckInfo2() {
    const auto all = List(sceKernelGetModuleList);
    const auto title = List(__sys_dynlib_get_list2_nid_postfix);
    Require(title.size() < all.size());
    for (const auto handle : all) {
        ModuleInfo info{};
        info.st_size = sizeof(ModuleInfo);
        info.name[0] = 'x';
        if (std::count(title.begin(), title.end(), handle) == 0) {
            RequireErrno(__sys_dynlib_get_info2_nid_postfix(handle, &info), 1);
            Require(info.name[0] == 'x');
            continue;
        }
        ModuleInfo expected{};
        expected.st_size = sizeof(ModuleInfo);
        Require(__sys_dynlib_get_info2_nid_postfix(handle, &info) == 0);
        Require(sceKernelGetModuleInfo2(handle, &expected) == 0);
        Require(std::memcmp(&info, &expected, sizeof(info)) == 0);
        ModuleInfo sized{};
        sized.st_size = 0x158;
        RequireErrno(__sys_dynlib_get_info2_nid_postfix(handle, &sized), 22);
        RequireErrno(__sys_dynlib_get_info2_nid_postfix(handle, nullptr), 14);
    }
    ModuleInfo absent{};
    absent.st_size = sizeof(ModuleInfo);
    RequireErrno(__sys_dynlib_get_info2_nid_postfix(-1, &absent), 3);
}

static void* Member(KernelModule handle, std::uint64_t member) {
    void* value = reinterpret_cast<void*>(std::uintptr_t{1});
    Require(dynlib_get_obj_member_nid_postfix(handle, member, &value) == 0);
    return value;
}

static void* Address(std::uint64_t value) {
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(value));
}

static void CheckObjMember() {
    for (const auto handle : List(sceKernelGetModuleList)) {
        ModuleInfoEx info{};
        info.st_size = sizeof(ModuleInfoEx);
        Require(sceKernelGetModuleInfoInternal(handle, &info) == 0);
        Require(Member(handle, 3) == Address(info.eh_frame_hdr_addr));
        Require(Member(handle, 4) == Address(info.eh_frame_addr));
        Require(Member(handle, 0x103) == Address(info.eh_frame_hdr_addr));
#if !defined(_WIN32) && !defined(__APPLE__)
        Require(Member(handle, 1) == Address(info.init_proc_addr));
        Require(Member(handle, 2) == Address(info.fini_proc_addr));
        Require(Member(handle, 7) == Address(info.tls_init_addr));
#endif
        for (const std::uint64_t member : {0, 5, 6, 9, 255, 0x100}) {
            void* untouched = nullptr;
            RequireErrno(dynlib_get_obj_member_nid_postfix(handle, member, &untouched), 22);
            Require(untouched == nullptr);
        }
        RequireErrno(dynlib_get_obj_member_nid_postfix(handle, 3, reinterpret_cast<void**>(std::uintptr_t{0x10})), 14);
    }
    void* untouched = nullptr;
    RequireErrno(dynlib_get_obj_member_nid_postfix(-1, 3, &untouched), 3);
    RequireErrno(dynlib_get_obj_member_nid_postfix(-1, 0, &untouched), 3);
    Require(untouched == nullptr);
}

static void CheckRefused() {
    const auto handle = List(sceKernelGetModuleList).front();
    ModuleInfo info{};
    info.st_size = sizeof(ModuleInfo);
    std::vector<KernelModule> handles(4, -1);
    std::size_t count = 99;
    RequireErrno(__sys_dynlib_get_info_for_libdbg_nid_postfix(handle, &info), 1);
    RequireErrno(__sys_dynlib_get_list_for_libdbg_nid_postfix(handles.data(), handles.size(), &count), 1);
    Require(count == 99 && handles.front() == -1);
    void* out = nullptr;
    int actual = 7;
    char metadata[16] = {};
    RequireErrno(__sys_dl_get_info_nid_postfix(0, handle, &out), 1);
    RequireErrno(__sys_dl_get_list_nid_postfix(0, handles.data(), static_cast<int>(handles.size()), &actual), 1);
    RequireErrno(__sys_dl_get_metadata_nid_postfix(0, handle, metadata, sizeof(metadata), &actual), 1);
    Require(out == nullptr && actual == 7 && handles.front() == -1);
}

int main() {
    CheckList2();
    CheckInfo2();
    CheckObjMember();
    CheckRefused();
    return 0;
}
