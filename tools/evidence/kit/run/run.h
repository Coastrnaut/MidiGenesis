// MG-1043: kit plan, kit run, kit parity, kit overhead and kit operations (contract:
// specs/1043-mg-1043-kit-operation-registry/contracts/cli.md). MG-1322 (contract:
// specs/1322-mg-1322-privacy-provider-experiment-runner-mg-evidence-operator-crea/contracts/campaign.md): kit run
// --resume --rerun-interrupted runs an interrupted cell once more in the no-send modes, and kit campaign-check checks a
// run folder for one result per cell, no finished cell run again and no cap passed.
#pragma once

#include "../kit.h"
#include "cli.h"

#include <cstdint>
#include <filesystem>
#include <set>
#include <string>
#include <vector>

namespace mgevidence::kit {

inline constexpr const char* kPlanSchema = "mg.kit.plan/1";
inline constexpr const char* kResultSchema = "mg.kit.result/1";
inline constexpr const char* kOrderGenerator = "mg.kit.order/1";
inline constexpr const char* kBriefsSchema = "mg.kit.briefs/1";
inline constexpr const char* kEnvironmentSchema = "mg.kit.environment/1";

// mg.kit.order/1 (normative, contracts/cli.md): SplitMix64 seeded with master XOR (briefIndex * 0x9E3779B97F4A7C15).
struct OrderGen {
    std::uint64_t s;
    OrderGen(std::uint64_t master, std::uint64_t briefIndex);
    std::uint64_t next();
};
// The arm order of one brief (indices into the definition's arm list) and the brief seed of each definition seed.
std::vector<std::size_t> armOrder(OrderGen& g, std::size_t arms);

// The plan's sha256: sha256 of the compact canonical plan without plan_sha256, plus LF.
std::string planSha256(const mg::Json& plan);

// MG-1764: each cell's private folder. freshCellWorkspace removes a leftover `<root>/work/<cell id>/`, creates it and its
// `cache/` and returns the folder; a failure throws EvidenceError 5 `evidence.kit.cell_workspace`.
std::filesystem::path freshCellWorkspace(const std::filesystem::path& root, const std::string& cellId);
// MG-1764: the sha256 of the folder listing: one line per entry, `<path>\t<dir|bytes>\t<sha256 or ->`, paths relative to
// `dir` with `/` separators, in byte order, each line LF-terminated.
std::string workspaceListingSha256(const std::filesystem::path& dir);
// The files of a run folder outside the places of its cells; compared before and after a cell to find stray files.
std::set<std::string> filesOutside(const std::filesystem::path& root);
// MG-1322: kit campaign-check (campaign.cpp), read-only.
Command campaignCheckCommand();
std::vector<Command> runCommands();  // kit plan | run | parity | overhead | operations | campaign-check

}  // namespace mgevidence::kit
