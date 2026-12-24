#include "AppArchiveFixture.hpp"
#include "prx/libSceFiber/include/Api.hpp"
#include "prx/libc/include/Api.hpp"
#include "prx/libc/include/general/VabiMacros.hpp"
#include "prx/libkernel/include/Api.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

namespace {

constexpr std::size_t ContextBytes = 64 * 1024;
constexpr std::size_t GuardBytes = 256 * 1024;
constexpr std::size_t FileBytes = 200 * 1024 + 123;
constexpr std::uint8_t GuardFill = 0xA5;
constexpr int ProtectionRead = 1;
constexpr int MapPrivate = 2;

void Check(bool condition, const char* message) {
    if (condition) return;
    std::fprintf(stderr, "%s\n", message);
    std::exit(1);
}

struct Call {
    void (*run)(std::vector<char>& contents);
    std::vector<char> contents;
    std::uintptr_t frame = 0;
};

void ReadStream(std::vector<char>& contents) {
    FileStream* stream = fopen_nid_postfix("/app0/Data/Big.bin", "rb");
    if (stream == nullptr) return;
    contents.resize(FileBytes);
    contents.resize(fread_nid_postfix(contents.data(), 1, contents.size(), stream));
    fclose_nid_postfix(stream);
}

void MapFile(std::vector<char>& contents) {
    const int descriptor = open_nid_postfix("/app0/Data/Big.bin", 0, 0);
    if (descriptor < 0) return;
    void* address = mmap_nid_postfix(nullptr, FileBytes, ProtectionRead, MapPrivate, descriptor, 0);
    close_nid_postfix(descriptor);
    if (address == reinterpret_cast<void*>(static_cast<std::intptr_t>(-1))) return;
    contents.assign(static_cast<const char*>(address), static_cast<const char*>(address) + FileBytes);
    munmap_nid_postfix(address, FileBytes);
}

void APS5_VABI Entry(std::uint64_t argument, std::uint64_t) {
    auto& call = *reinterpret_cast<Call*>(argument);
    volatile char local = 0;
    call.frame = reinterpret_cast<std::uintptr_t>(&local);
    call.run(call.contents);
    sceFiberReturnToThread(0, nullptr);
    std::abort();
}

void CheckOnFiber(const char* name, void (*run)(std::vector<char>&)) {
    Call call{run, {}};
    std::vector<std::uint8_t> memory(GuardBytes + ContextBytes + 16, GuardFill);
    const auto aligned = (reinterpret_cast<std::uintptr_t>(memory.data()) + 15) & ~std::uintptr_t{15};
    const auto context = aligned + GuardBytes;
    alignas(16) std::uint8_t storage[256]{};
    auto* fiber = reinterpret_cast<FiberObject*>(storage);
    Check(_sceFiberInitializeImpl_nid_postfix(fiber, name, Entry, reinterpret_cast<std::uint64_t>(&call), reinterpret_cast<void*>(context), ContextBytes, nullptr, 0) == 0, "the fiber was not created");
    Check(sceFiberRun_nid_postfix(fiber, 0, nullptr) == 0, "the fiber did not run");
    Check(sceFiberFinalize(fiber) == 0, "the fiber was not destroyed");
    Check(call.frame >= context && call.frame < context + ContextBytes, "the fiber did not run on its own context");
    Check(call.contents == AppArchiveFixture::Pattern(FileBytes), "the archived file was not read");
    const auto* guard = reinterpret_cast<const std::uint8_t*>(aligned);
    const auto* touched = std::find_if(guard, guard + GuardBytes, [](std::uint8_t value) { return value != GuardFill; });
    if (touched != guard + GuardBytes) {
        std::fprintf(stderr, "%s wrote as far as %zu bytes below a %zu-byte fiber context\n", name, static_cast<std::size_t>(guard + GuardBytes - touched), ContextBytes);
        std::exit(1);
    }
}

}

int main(int argc, char** argv) {
    const std::string mode = argc == 2 ? argv[1] : "";
    Check(mode == "fopen" || mode == "mmap", "usage: guest_fiber_app_archive_tests fopen|mmap");
    const auto root = AppArchiveFixture::EnterFreshRoot("anyps5-fiber-app-archive");
    AppArchiveFixture::WriteArchive(root / "app0.zar", {{"Data/Big.bin", AppArchiveFixture::Pattern(FileBytes)}});
    CheckOnFiber(mode.c_str(), mode == "fopen" ? ReadStream : MapFile);
    std::filesystem::current_path(root.parent_path());
    std::error_code error;
    std::filesystem::remove_all(root, error);
    return 0;
}
