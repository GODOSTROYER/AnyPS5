#include "prx/libSceAgcDriver/Execution/include/VulkanDevice.hpp"
#include "prx/libSceAgcDriver/Graphics/include/Draw.hpp"
#include "Recompiler.hpp"
#include "SpirvBackend/SpirvSpannedUniformity.hpp"
#include "VulkanTestDevice.hpp"
#include "ExecutionHelpers.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace {

using AgcDriver::Graphics::Require;
using ShaderRecompiler::ShaderStage;

constexpr std::uint32_t InactiveLanes = 8;
constexpr std::uint32_t PartnerDistance = 8;
constexpr std::uint32_t ScalarBefore = 0x100;
constexpr std::uint32_t LaneValue = 0x1000;
constexpr std::uint32_t LdsDwords = 64;
alignas(256) std::array<std::uint32_t, 2u * 64u> Output{};
std::vector<std::string> Mismatches;

alignas(256) constexpr std::array<std::uint32_t, 25> LdsWave32{
    0x34040082u, 0xb0050100u, 0x7d860088u, 0xbe863c6au, 0xbf88000du, 0x4a0200ffu, 0x00001000u, 0xd8340000u,
    0x00000102u, 0x4a060088u, 0x4a0800d0u, 0x7d8806a0u, 0x02060704u, 0x34060682u, 0xd8d80000u, 0x04000003u,
    0xbf8cc07fu, 0x80058105u, 0x887e067eu, 0x7e0a0205u, 0xe0701000u, 0x80000502u, 0xe0701080u, 0x80000402u,
    0xbf810000u,
};

alignas(256) constexpr std::array<std::uint32_t, 27> FlatWave32{
    0x34040082u, 0xb0050100u, 0x7d860088u, 0xbe863c6au, 0xbf88000fu, 0x4a0200ffu, 0x00001000u, 0xd8340000u,
    0x00000102u, 0x4a060088u, 0x4a0800d0u, 0x7d8806a0u, 0x02060704u, 0x340c0682u, 0xbe9604ebu, 0x7e0e0217u,
    0xdc300000u, 0x047d0006u, 0xbf8c0070u, 0x80058105u, 0x887e067eu, 0x7e0a0205u, 0xe0701000u, 0x80000502u,
    0xe0701080u, 0x80000402u, 0xbf810000u,
};

alignas(256) constexpr std::array<std::uint32_t, 26> LdsWave64{
    0x34040082u, 0xb0050100u, 0x7d860088u, 0xbe86246au, 0xbf88000eu, 0x4a0200ffu, 0x00001000u, 0xd8340000u,
    0x00000102u, 0x4a060088u, 0x4a0800ffu, 0xffffffd0u, 0x7d8806c0u, 0x02060704u, 0x34060682u, 0xd8d80000u,
    0x04000003u, 0xbf8cc07fu, 0x80058105u, 0x88fe067eu, 0x7e0a0205u, 0xe0701000u, 0x80000502u, 0xe0701100u,
    0x80000402u, 0xbf810000u,
};

void Run(AgcDriver::VulkanDevice& device, std::span<const std::uint32_t> code, std::uint32_t waveSize, const std::string& name) {
    const auto target = device.ComputeTarget(waveSize);
    std::vector<std::uint32_t> userData(4, 0u);
    const auto output = BufferDescriptor(Output.data(), waveSize * 8u);
    std::copy(output.begin(), output.end(), userData.begin());
    const std::array<ShaderRecompiler::MemoryRegion, 1> memory{{{reinterpret_cast<std::uintptr_t>(code.data()), std::as_bytes(code)}}};
    const ShaderRecompiler::ShaderComputeStageInfo compute{{waveSize, 1, 1}, LdsDwords, {false, false, false}, false, 1};
    ShaderRecompiler::RecompileRequest request{
        {ShaderStage::Compute, reinterpret_cast<std::uintptr_t>(code.data()), code, 0, {}},
        {waveSize, 0, userData, compute, std::nullopt, std::nullopt, memory},
        target,
        {0, 0, 0, 128}
    };
    request.useCache = false;
    const auto result = ShaderRecompiler::Recompile(request);
    if (target.subgroupSize < waveSize) {
        if (const auto reason = ShaderRecompiler::SpannedBarrierInDivergentFlow(result.spirv.Words())) Mismatches.push_back(name + " on " + std::to_string(target.subgroupSize) + "-lane host subgroups: " + *reason);
    }
    Output.fill(0xdeadbeefu);
    device.Dispatch(result, 1, 1, 1, {}, reinterpret_cast<std::uintptr_t>(code.data()));
    device.WaitIdle();
    for (std::uint32_t lane = 0; lane < waveSize; ++lane) {
        if (Output[lane] != ScalarBefore + 1u) Mismatches.push_back(name + ": lane " + std::to_string(lane) + " read s5 as " + Hex(Output[lane]) + " after the branch that lanes " + std::to_string(InactiveLanes) + "-" + std::to_string(waveSize - 1u) + " take, expected " + Hex(ScalarBefore + 1u));
        if (lane < InactiveLanes) continue;
        const auto partner = lane + PartnerDistance < waveSize ? lane + PartnerDistance : lane + PartnerDistance + InactiveLanes - waveSize;
        if (Output[waveSize + lane] != LaneValue + partner) Mismatches.push_back(name + ": lane " + std::to_string(lane) + " read " + Hex(Output[waveSize + lane]) + " from lane " + std::to_string(partner) + "'s LDS slot, expected " + Hex(LaneValue + partner));
    }
}

}

int main() {
    try {
        const auto device = OpenVulkanTestDevice();
        if (!device) return VulkanTestSkipped;
        Run(*device, LdsWave32, 32, "wave32 ds_read_b32");
        Run(*device, FlatWave32, 32, "wave32 flat_load_dword");
        Run(*device, LdsWave64, 64, "wave64 ds_read_b32");
        for (const auto& mismatch : Mismatches) std::cerr << mismatch << '\n';
        Require(Mismatches.empty(), std::to_string(Mismatches.size()) + " mismatches in single-wave programs with LDS accesses in a wave-mask branch");
        std::puts("LDS wave-mask branch tests passed");
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
