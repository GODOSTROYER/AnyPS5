#pragma once

#include "SceTypes.hpp"

#include <cstdint>

extern "C" {

int APS5_VABI __sys_dynlib_load_prx_nid_postfix(const char* path, std::uint32_t flags, std::int32_t* handle, void* reserved);
int APS5_VABI __sys_dynlib_unload_prx_nid_postfix(std::int32_t handle, std::uint64_t args, const void* argp);

}
