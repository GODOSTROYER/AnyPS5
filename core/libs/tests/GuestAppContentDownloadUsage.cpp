#include "prx/libSceAppContent/include/Api.hpp"
#include "prx/libSceAppContent/include/DownloadDataUsage.hpp"
#include "prx/libc/include/General.hpp"
#include "ProcessParametersFixture.hpp"

#include <array>
#include <cerrno>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

namespace {

constexpr std::size_t QuotaKb = 1024;
constexpr int Folders = 4;

std::filesystem::path backing;
std::filesystem::path target;
AppContentMountPoint mount{};
int hookCalls = 0;

void Require(bool condition, const std::string& message) {
    if (condition) return;
    std::fprintf(stderr, "AppContent download usage: %s\n", message.c_str());
    std::exit(1);
}

void WriteFile(const std::filesystem::path& path, std::uintmax_t bytes) {
    { std::ofstream output(path, std::ios::binary); }
    std::filesystem::resize_file(path, bytes);
}

void Fill() {
    std::filesystem::remove_all(backing);
    std::filesystem::create_directories(backing);
    for (int index = 0; index < Folders; ++index) {
        const auto folder = backing / ("folder" + std::to_string(index));
        std::filesystem::create_directories(folder / "nested");
        WriteFile(folder / "data", 1025);
        WriteFile(folder / "nested" / "data", 1);
        WriteFile(backing / ("file" + std::to_string(index)), 4096);
    }
}

void CheckUsed(std::size_t usedKb, const std::string& name) {
    std::array<std::size_t, 3> output{12345, 0, 67890};
    hookCalls = 0;
    int result = -1;
    errno = EBUSY;
    try {
        result = sceAppContentDownloadDataGetAvailableSpaceKb(&mount, &output[1]);
    } catch (const std::exception& error) {
        Require(false, name + ": the query threw " + error.what());
    }
    const int queryErrno = errno;
    Require(result == 0, name + ": the query failed");
    Require(queryErrno == EBUSY, name + ": the query changed errno");
    Require(output[0] == 12345 && output[2] == 67890, name + ": the query wrote outside its output");
    Require(output[1] == QuotaKb - usedKb, name + ": expected " + std::to_string(QuotaKb - usedKb) + " KB, got " + std::to_string(output[1]));
}

void CheckRace(DownloadDataUsageEntryHook hook, const std::filesystem::path& path, std::size_t usedKb, const std::string& name) {
    Fill();
    target = path;
    SetDownloadDataUsageEntryHookForTest_nid_no_patch(hook);
    CheckUsed(usedKb, name);
    SetDownloadDataUsageEntryHookForTest_nid_no_patch(nullptr);
    Require(hookCalls == 1, name + ": the entry was not changed during the scan");
}

void RemoveTarget(const std::filesystem::path& path) {
    if (path != target) return;
    ++hookCalls;
    std::filesystem::remove_all(path);
}

void ReplaceWithFile(const std::filesystem::path& path) {
    if (path != target) return;
    RemoveTarget(path);
    WriteFile(path, 0);
}

void ReplaceWithFolder(const std::filesystem::path& path) {
    if (path != target) return;
    RemoveTarget(path);
    std::filesystem::create_directory(path);
}

void RemoveListedFolder(const std::filesystem::path& path) {
    if (hookCalls == 0 && std::filesystem::is_directory(target)) RemoveTarget(target);
    else target = path;
}

void ReplaceListedFolder(const std::filesystem::path& path) {
    if (hookCalls == 0 && std::filesystem::is_directory(target)) ReplaceWithFile(target);
    else target = path;
}

void RemoveEverything(const std::filesystem::path&) {
    if (hookCalls++ != 0) return;
    for (int index = 0; index < Folders; ++index) {
        std::filesystem::remove_all(backing / ("folder" + std::to_string(index)));
        std::filesystem::remove(backing / ("file" + std::to_string(index)));
    }
}

void CheckVanishingEntries() {
    constexpr std::size_t fileKb = 4;
    constexpr std::size_t folderKb = 3;
    constexpr std::size_t allKb = Folders * (fileKb + folderKb);
    Fill();
    CheckUsed(allKb, "nothing vanishes");
    for (int index = 0; index < Folders; ++index) {
        const auto number = std::to_string(index);
        const auto file = backing / ("file" + number);
        const auto folder = backing / ("folder" + number);
        CheckRace(RemoveTarget, file, allKb - fileKb, "removed file " + number);
        CheckRace(ReplaceWithFolder, file, allKb - fileKb, "file " + number + " replaced by a folder");
        CheckRace(RemoveTarget, folder, allKb - folderKb, "removed folder " + number);
        CheckRace(ReplaceWithFile, folder, allKb - folderKb, "folder " + number + " replaced by a file");
        CheckRace(RemoveTarget, folder / "data", allKb - 2, "removed file in folder " + number);
        CheckRace(RemoveTarget, folder / "nested", allKb - 1, "removed folder in folder " + number);
    }
    CheckRace(RemoveListedFolder, {}, allKb - folderKb, "folder removed after it was listed");
    CheckRace(ReplaceListedFolder, {}, allKb - folderKb, "folder replaced by a file after it was listed");
    Fill();
    SetDownloadDataUsageEntryHookForTest_nid_no_patch(RemoveEverything);
    CheckUsed(0, "everything removed");
    SetDownloadDataUsageEntryHookForTest_nid_no_patch(nullptr);
}

void CheckLinks() {
#ifndef _WIN32
    const auto outside = backing.parent_path() / "outside";
    std::filesystem::create_directory(outside);
    WriteFile(outside / "data", 8192);
    std::filesystem::remove_all(backing);
    std::filesystem::create_directories(backing);
    std::filesystem::create_symlink(outside / "data", backing / "file-link");
    std::filesystem::create_directory_symlink(outside, backing / "folder-link");
    std::filesystem::create_symlink(outside / "missing", backing / "dangling-link");
    CheckUsed(8, "links");
    std::filesystem::create_symlink("loop", backing / "loop");
    std::size_t available = 12345;
    bool failed = false;
    try {
        sceAppContentDownloadDataGetAvailableSpaceKb(&mount, &available);
    } catch (const std::filesystem::filesystem_error& error) {
        failed = error.code() == std::errc::too_many_symbolic_link_levels;
    }
    Require(failed && available == 12345, "a host error was not reported");
#endif
}

}

int main() {
    static std::array<std::byte, 64> process{};
    Require(ProcessParametersFixture::Install(process.data(), process.size()), "could not install process parameters");
    const std::uint32_t sdkVersion = 0x01500000;
    std::memcpy(process.data() + 16, &sdkVersion, sizeof(sdkVersion));
    const auto original = std::filesystem::current_path();
    const auto directory = original / ("appcontent-download-usage-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    Require(std::filesystem::create_directory(directory), "could not create test directory");
    std::filesystem::current_path(directory);
    std::filesystem::create_directories("app0/sce_sys");
    {
        std::ofstream param("app0/sce_sys/param.json", std::ios::binary);
        param << R"({"titleId":"PPSA00000","localizedParameters":{"en-US":{"titleName":"Example"}},"downloadDataSize":1})";
        Require(static_cast<bool>(param), "could not write metadata");
    }
    AppContentInitParam init{};
    AppContentBootParam boot{};
    Require(sceAppContentInitialize(&init, &boot) == 0, "could not initialize");
    std::memcpy(mount.data, "/download0", 11);
    backing = ResolvePath_nid_no_patch("/download0");
    std::filesystem::create_directories(backing);
    Require(std::filesystem::space(backing).available > 2 * 1024 * 1024, "test needs 2 MiB of host space");
    CheckVanishingEntries();
    CheckLinks();
    std::filesystem::current_path(original);
    std::filesystem::remove_all(directory);
}
