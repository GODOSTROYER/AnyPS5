#ifndef RELINKER_ANALYSIS_REFERENCEDDATATABLES_HPP
#define RELINKER_ANALYSIS_REFERENCEDDATATABLES_HPP

#include <relinker/analysis/UnusedNidFilter/StrictReachability.hpp>
#include <cstdint>
#include <span>
#include <utility>
#include <vector>

namespace Relinker {

std::vector<CodeRange> FindReferencedDataTables(std::span<const std::uint8_t> image, const std::vector<ProgramHeader>& headers, const std::vector<std::pair<VirtualAddress, VirtualAddress>>& functions, const std::vector<CodeRange>& knownTables);

}

#endif
