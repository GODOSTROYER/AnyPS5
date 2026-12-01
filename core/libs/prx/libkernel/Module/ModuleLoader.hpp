#ifndef CORE_LIBS_PRX_LIBKERNEL_MODULE_MODULELOADER_HPP
#define CORE_LIBS_PRX_LIBKERNEL_MODULE_MODULELOADER_HPP

#include <cstdint>
#include <string>

extern "C" void* OpenModuleWithoutStart_nid_no_patch(const char* path, int flags);
extern "C" std::int32_t ModuleIdForHandle_nid_no_patch(const void* handle);
extern "C" std::int32_t LoadedModuleId_nid_no_patch(const char* path);
extern "C" std::int32_t LoadModuleWithoutStart_nid_no_patch(const std::string& path);
extern "C" int ReleaseModuleReference_nid_no_patch(std::int32_t id);

#endif
