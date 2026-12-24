#include <relinker/analysis/ReferencedDataTables.hpp>
#include <relinker/analysis/RelativeJumpTables.hpp>
#include <relinker/analysis/SyscallScanner.hpp>
#include <relinker/parsing/ElfReader.hpp>
#include <relinker/parsing/RelrRelocations.hpp>
#include <elfpatcher/general/ElfConstants.hpp>
#include <io/BufferUtils.hpp>
#include <codegen/CodegenException.hpp>
#include <algorithm>
#include <cstring>
#include <exception>
#include <limits>
#include <map>
#include <unordered_set>

namespace Relinker {

namespace {

constexpr std::size_t MaxDataProofSteps = 4096;
constexpr std::size_t MaxDataTableRounds = 8;
constexpr VirtualAddress MaxPaddingBeforeTable = 0x1000;

struct ExecutableSegment {
    VirtualAddress Address;
    std::span<const std::uint8_t> Code;
};

struct CodeGap {
    CodeRange Range;
    bool Refused;
};

struct CodeReferences {
    std::vector<VirtualAddress> Targets;
    std::unordered_set<VirtualAddress> Branches;
    std::vector<VirtualAddress> Loads;
};

bool IsInvalidInstruction(const Codegen::DecodedInstructionInfo& info) {
    return !info.IsTwoByteOpcode && IsInvalid64BitSingleByteOpcode(info.Opcode);
}

bool OnlyReachesInvalidInstructions(std::span<const std::uint8_t> segment, VirtualAddress segmentVAddr, VirtualAddress start, const Codegen::X64InstructionDecoder& decoder) {
    std::vector<std::size_t> pending{static_cast<std::size_t>(start - segmentVAddr)};
    std::unordered_set<std::size_t> visited;
    bool invalid = false;
    while (!pending.empty()) {
        auto pos = pending.back();
        pending.pop_back();
        while (visited.insert(pos).second) {
            if (visited.size() > MaxDataProofSteps) return false;
            if (pos >= segment.size()) {
                invalid = true;
                break;
            }
            if (segment[pos] == 0xcc) break;
            Codegen::DecodedInstructionInfo info;
            try {
                info = decoder.DecodeInstruction(segment.data() + pos, segment.size() - pos);
            } catch (const Codegen::CodegenException&) {
                invalid = true;
                break;
            }
            if (IsInvalidInstruction(info)) {
                invalid = true;
                break;
            }
            const bool interrupt = !info.IsTwoByteOpcode && (info.Opcode == 0xcd || info.Opcode == 0xf1 || info.Opcode == 0xf4);
            if (interrupt || IsForbiddenSyscallInstruction(segment, pos, info)) return false;
            if (info.FlowKind == Codegen::ControlFlowKind::ConditionalBranch) {
                const auto target = DirectBranchTarget(segmentVAddr + pos, info, segmentVAddr, segment.size());
                if (!target) return false;
                pending.push_back(static_cast<std::size_t>(*target - segmentVAddr));
            } else if (info.FlowKind != Codegen::ControlFlowKind::Sequential) {
                return false;
            }
            pos += info.Length;
        }
    }
    return invalid;
}

void AddReferences(CodeReferences& references, std::span<const std::uint8_t> code, VirtualAddress address, const Codegen::DecodedInstructionInfo& info, std::vector<VirtualAddress>* loads) {
    const auto next = address + info.Length;
    if (info.HasRipRelativeDisp) {
        std::int32_t displacement = 0;
        std::memcpy(&displacement, code.data() + info.RipRelativeDispOffset, sizeof(displacement));
        const auto target = RelativeTarget(next, displacement);
        if (!target) return;
        references.Targets.push_back(*target);
        if (loads != nullptr && !info.IsTwoByteOpcode && info.Opcode == 0x8d) loads->push_back(*target);
    } else if (info.HasBranchTarget) {
        const auto target = RelativeTarget(next, info.BranchDisp);
        if (!target) return;
        references.Targets.push_back(*target);
        references.Branches.insert(*target);
    }
}

std::vector<VirtualAddress> ImageReferences(std::span<const std::uint8_t> image, const std::vector<ProgramHeader>& headers) {
    using namespace Elfpatcher;
    const ElfReader reader({image.begin(), image.end()});
    const auto& bytes = reader.GetRawBytes();
    std::map<std::int64_t, std::uint64_t> tags;
    std::vector<Domain::DynamicTag> relrTags;
    for (const auto& header : headers) {
        if (header.Type != PT_DYNAMIC) continue;
        for (const auto& tag : reader.ReadDynamicTags(header)) {
            tags[tag.Tag] = tag.Value;
            if (tag.Tag == DT_RELR || tag.Tag == DT_RELRSZ || tag.Tag == DT_RELRENT) relrTags.push_back(tag);
        }
    }
    std::vector<VirtualAddress> references{reader.ReadHeader().EntryPoint};
    for (const auto tag : {DT_OS_SYMTAB, DT_OS_RELA, DT_OS_JMPREL})
        if (tags.contains(tag)) throw RelinkerException("Dynamic table without PT_SCE_DYNLIBDATA");
    for (const auto tag : {DT_INIT, DT_FINI, DT_OS_INIT, DT_OS_FINI})
        if (tags.contains(tag)) references.push_back(tags.at(tag));
    const auto visitTable = [&](const std::int64_t addressTag, const std::int64_t sizeTag, const std::uint64_t stride, const auto& visit) {
        if (!tags.contains(addressTag) || !tags.contains(sizeTag) || tags.at(sizeTag) < stride) return;
        const auto begin = reader.TranslateVirtualAddress(tags.at(addressTag));
        for (std::uint64_t offset = 0; tags.at(sizeTag) - offset >= stride; offset += stride) visit(begin + offset);
    };
    for (const auto& [addressTag, sizeTag] : {std::pair{DT_INIT_ARRAY, DT_INIT_ARRAYSZ}, std::pair{DT_FINI_ARRAY, DT_FINI_ARRAYSZ}, std::pair{DT_PREINIT_ARRAY, DT_PREINIT_ARRAYSZ}, std::pair{DT_OS_INIT_ARRAY, DT_OS_INIT_ARRAYSZ}, std::pair{DT_OS_FINI_ARRAY, DT_OS_FINI_ARRAYSZ}, std::pair{DT_OS_PREINIT_ARRAY, DT_OS_PREINIT_ARRAYSZ}})
        visitTable(addressTag, sizeTag, 8, [&](const FileByteOffset entry) { references.push_back(Io::ReadU64(bytes, entry)); });
    const auto symbolsBegin = tags.contains(DT_SYMTAB) ? reader.TranslateVirtualAddress(tags.at(DT_SYMTAB)) : 0;
    for (const auto& [addressTag, sizeTag] : {std::pair{DT_RELA, DT_RELASZ}, std::pair{DT_JMPREL, DT_PLTRELSZ}})
        visitTable(addressTag, sizeTag, 24, [&](const FileByteOffset entry) {
            const auto symbol = Io::ReadU64(bytes, entry + 8) >> 32;
            const auto value = symbol != 0 && symbolsBegin != 0 ? Io::ReadU64(bytes, symbolsBegin + symbol * 24 + 8) : 0;
            references.push_back(value + Io::ReadU64(bytes, entry + 16));
        });
    for (const auto& [slot, target] : ReadRelrRelocations(bytes, headers, relrTags)) references.push_back(target);
    if (symbolsBegin == 0) return references;
    const auto symbols = tags.at(DT_SYMTAB);
    auto symbolsEnd = std::numeric_limits<VirtualAddress>::max();
    for (const auto& header : headers)
        if (header.Type == PT_LOAD && symbols >= header.MappedAddress && symbols - header.MappedAddress < header.FileSize) symbolsEnd = std::min(symbolsEnd, header.MappedAddress + header.FileSize);
    for (const auto tag : {DT_HASH, DT_GNU_HASH, DT_STRTAB, DT_RELA, DT_JMPREL, DT_RELR})
        if (tags.contains(tag) && tags.at(tag) > symbols) symbolsEnd = std::min(symbolsEnd, tags.at(tag));
    for (std::uint64_t offset = 0; symbolsEnd - symbols - offset >= 24; offset += 24)
        if (Io::ReadU16(bytes, symbolsBegin + offset + 6) != SHN_UNDEF) references.push_back(Io::ReadU64(bytes, symbolsBegin + offset + 8));
    return references;
}

std::vector<CodeRange> UncoveredRanges(const ExecutableSegment& segment, std::vector<CodeRange> covered) {
    std::sort(covered.begin(), covered.end(), [](const CodeRange& left, const CodeRange& right) { return left.Begin < right.Begin; });
    const auto end = segment.Address + segment.Code.size();
    std::vector<CodeRange> gaps;
    auto position = segment.Address;
    for (const auto& range : covered) {
        if (range.End <= position) continue;
        if (range.Begin >= end) break;
        if (range.Begin > position) gaps.push_back({position, range.Begin});
        position = range.End;
        if (position >= end) return gaps;
    }
    gaps.push_back({position, end});
    return gaps;
}

bool DecodesWithoutSyscall(std::span<const std::uint8_t> code, std::size_t from, std::size_t to, const Codegen::X64InstructionDecoder& decoder) {
    for (auto pos = from; pos < to;) {
        try {
            const auto info = decoder.DecodeInstruction(code.data() + pos, code.size() - pos);
            if (IsForbiddenSyscallInstruction(code, pos, info)) return false;
            pos += info.Length;
        } catch (const Codegen::CodegenException&) {
            return std::all_of(code.begin() + static_cast<std::ptrdiff_t>(pos), code.end(), [](const std::uint8_t byte) { return byte == 0; });
        }
    }
    return true;
}

}

std::vector<CodeRange> FindReferencedDataTables(std::span<const std::uint8_t> image, const std::vector<ProgramHeader>& headers, const std::vector<std::pair<VirtualAddress, VirtualAddress>>& functions, const std::vector<CodeRange>& knownTables) {
    const Codegen::X64InstructionDecoder decoder;
    std::vector<CodeRange> covered(knownTables);
    for (const auto& [begin, end] : functions)
        if (end > begin) covered.push_back({begin, end});
    if (covered.size() == knownTables.size()) return {};
    std::vector<ExecutableSegment> segments;
    std::vector<std::vector<CodeGap>> gaps;
    bool refused = false;
    for (const auto& header : headers) {
        if (header.Type != 1 || (header.Flags & 1) == 0 || header.FileSize == 0 || header.Offset > image.size() || header.FileSize > image.size() - header.Offset) continue;
        if (header.FileSize > std::numeric_limits<VirtualAddress>::max() - header.MappedAddress) throw RelinkerException("Text section range exceeds the address space");
        const auto& segment = segments.emplace_back(ExecutableSegment{header.MappedAddress, image.subspan(header.Offset, header.FileSize)});
        auto& segmentGaps = gaps.emplace_back();
        for (const auto& range : UncoveredRanges(segment, covered)) {
            segmentGaps.push_back({range, !DecodesWithoutSyscall(segment.Code, range.Begin - segment.Address, range.End - segment.Address, decoder)});
            refused = refused || segmentGaps.back().Refused;
        }
    }
    if (!refused) return {};

    std::vector<VirtualAddress> knownBegins;
    for (const auto& table : knownTables) knownBegins.push_back(table.Begin);
    std::sort(knownBegins.begin(), knownBegins.end());
    CodeReferences references;
    for (const auto& range : covered) references.Targets.push_back(range.Begin);
    for (const auto& segment : segments) {
        const auto segmentEnd = segment.Address + segment.Code.size();
        for (const auto& [begin, end] : functions) {
            if (begin < segment.Address || begin >= segmentEnd || end <= begin) continue;
            auto limit = std::min(end, segmentEnd);
            if (const auto table = std::upper_bound(knownBegins.begin(), knownBegins.end(), begin); table != knownBegins.end()) limit = std::min(limit, *table);
            std::vector<VirtualAddress> loads;
            auto address = begin;
            while (address < limit) {
                const auto code = segment.Code.subspan(address - segment.Address, limit - address);
                try {
                    const auto info = decoder.DecodeInstruction(code.data(), code.size());
                    AddReferences(references, code, address, info, &loads);
                    address += info.Length;
                } catch (const Codegen::CodegenException&) {
                    break;
                }
            }
            if (address == limit) references.Loads.insert(references.Loads.end(), loads.begin(), loads.end());
        }
    }
    try {
        const auto imageReferences = ImageReferences(image, headers);
        references.Targets.insert(references.Targets.end(), imageReferences.begin(), imageReferences.end());
    } catch (const std::exception&) {
        return {};
    }
    std::sort(references.Loads.begin(), references.Loads.end());

    for (std::size_t round = 0; round < MaxDataTableRounds; ++round) {
        std::sort(references.Targets.begin(), references.Targets.end());
        references.Targets.erase(std::unique(references.Targets.begin(), references.Targets.end()), references.Targets.end());
        std::vector<CodeRange> tables;
        CodeReferences gapReferences;
        for (std::size_t index = 0; index < segments.size(); ++index) {
            const auto& segment = segments[index];
            for (const auto& [gap, gapRefused] : gaps[index]) {
                for (auto address = gap.Begin; address < gap.End;) {
                    const auto load = std::lower_bound(references.Loads.begin(), references.Loads.end(), address);
                    if (gapRefused && load != references.Loads.end() && *load < gap.End && *load - address <= MaxPaddingBeforeTable && OnlyPadding(segment.Code, address - segment.Address, *load - segment.Address, decoder)) {
                        address = *load;
                        if (!references.Branches.contains(address) && OnlyReachesInvalidInstructions(segment.Code, segment.Address, address, decoder)) {
                            const auto following = std::upper_bound(references.Targets.begin(), references.Targets.end(), address);
                            const auto end = following == references.Targets.end() ? gap.End : std::min(gap.End, *following);
                            if (!ContainsSyscallStub(segment.Code.subspan(address - segment.Address, end - address))) {
                                tables.push_back({address, end});
                                address = end;
                                continue;
                            }
                        }
                    }
                    const auto code = segment.Code.subspan(address - segment.Address, gap.End - address);
                    try {
                        const auto info = decoder.DecodeInstruction(code.data(), code.size());
                        AddReferences(gapReferences, code, address, info, nullptr);
                        address += info.Length;
                    } catch (const Codegen::CodegenException&) {
                        ++address;
                    }
                }
            }
        }
        std::sort(gapReferences.Targets.begin(), gapReferences.Targets.end());
        const bool settled = std::none_of(tables.begin(), tables.end(), [&](const CodeRange& table) {
            const auto inside = std::upper_bound(gapReferences.Targets.begin(), gapReferences.Targets.end(), table.Begin);
            return gapReferences.Branches.contains(table.Begin) || (inside != gapReferences.Targets.end() && *inside < table.End);
        });
        if (settled) return tables;
        references.Targets.insert(references.Targets.end(), gapReferences.Targets.begin(), gapReferences.Targets.end());
        references.Branches.insert(gapReferences.Branches.begin(), gapReferences.Branches.end());
    }
    return {};
}

}
