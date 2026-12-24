#ifndef CORE_LIBS_PRX_LIBSCEAPPCONTENT_INCLUDE_DOWNLOADDATAUSAGE_HPP
#define CORE_LIBS_PRX_LIBSCEAPPCONTENT_INCLUDE_DOWNLOADDATAUSAGE_HPP

#include <filesystem>

using DownloadDataUsageEntryHook = void (*)(const std::filesystem::path& path);

extern "C" void SetDownloadDataUsageEntryHookForTest_nid_no_patch(DownloadDataUsageEntryHook hook);

#endif
