#pragma once

#include "SceTypes.hpp"

#include <cstddef>
#include <cstdint>

extern "C" {

int APS5_VABI __sys_dl_get_info_nid_postfix(int pid, KernelModule handle, void** info);
int APS5_VABI __sys_dl_get_list_nid_postfix(int pid, KernelModule* handles, int count, int* actual);
int APS5_VABI __sys_dl_get_metadata_nid_postfix(int pid, KernelModule handle, void* metadata, int size, int* actual);
int APS5_VABI __sys_dynlib_get_info2_nid_postfix(KernelModule handle, ModuleInfo* info);
int APS5_VABI __sys_dynlib_get_info_for_libdbg_nid_postfix(KernelModule handle, void* info);
int APS5_VABI __sys_dynlib_get_list2_nid_postfix(KernelModule* handles, std::size_t count, std::size_t* actual);
int APS5_VABI __sys_dynlib_get_list_for_libdbg_nid_postfix(KernelModule* handles, std::size_t count, std::size_t* actual);
int APS5_VABI dynlib_get_obj_member_nid_postfix(KernelModule handle, std::uint64_t member, void** value);

}
