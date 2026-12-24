#ifndef RELINKER_ANALYSIS_RELATIVEJUMPTABLES_HPP
#define RELINKER_ANALYSIS_RELATIVEJUMPTABLES_HPP

#include <relinker/analysis/UnusedNidFilter/StrictReachability.hpp>
#include <codegen/x86/X64InstructionDecoder.hpp>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace Relinker {

struct RelativeJumpTable {
    VirtualAddress Function;
    VirtualAddress Begin;
    VirtualAddress End;
};

std::size_t FindTrailingRelativeJumpTable(std::span<const std::uint8_t> code, VirtualAddress codeAddress = 0, std::size_t* tableEnd = nullptr, std::size_t unwindEnd = 0);
std::vector<RelativeJumpTable> FindRelativeJumpTables(std::span<const std::uint8_t> segment, VirtualAddress segmentVAddr, const std::vector<std::pair<VirtualAddress, VirtualAddress>>& functions);
bool OnlyPadding(std::span<const std::uint8_t> code, std::size_t from, std::size_t to, const Codegen::X64InstructionDecoder& decoder);
bool IsInvalid64BitSingleByteOpcode(std::uint8_t opcode);
bool IsForbiddenSyscallInstruction(std::span<const std::uint8_t> code, std::size_t pos, const Codegen::DecodedInstructionInfo& info);
std::optional<VirtualAddress> RelativeTarget(VirtualAddress next, std::int64_t displacement);
std::optional<VirtualAddress> DirectBranchTarget(VirtualAddress address, const Codegen::DecodedInstructionInfo& info, VirtualAddress rangeBegin, std::size_t rangeSize);

}

#endif
