// Frozen experiment entries (MG-914, Round 7 G6): the port of scripts/experiments/freeze.py. It reads
// docs/lab/round6/experiments-r6.md and keeps scripts/experiments/frozen.json (add-only) and the multiplicity registry
// scripts/experiments/multiplicity_registry.json, with freeze.py's problem and message texts, their order and the
// bytes of both files (json.dumps(indent=2, sort_keys=True) + "\n"). The runner (MG-915) uses resultPProblems.
// Portable standard C++; no Qt, no network.
#pragma once
#include "files.h"
#include "midigenesis/core/json.h"
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace mgevidence {

inline constexpr const char* kFrozenFile = "scripts/experiments/frozen.json";
inline constexpr const char* kRulesFile = "docs/lab/engineering/rounds/round6/claim-table-rules.md";
inline constexpr const char* kMultiplicityFile = "scripts/experiments/multiplicity_registry.json";
inline constexpr const char* kFrozenSchema = "midigenesis.r6.runner_frozen.v1";
inline constexpr const char* kMultiplicitySchema = "midigenesis.r6.multiplicity_registry.v1";
inline constexpr const char* kFreezeResultSchema = "mg.evidence.freeze/1";

// One experiment entry and the fields the runner records (freeze.Entry).
struct FreezeEntry {
    std::string id, text, sha256;
    std::optional<std::string> indexSha256;
    std::map<std::string, std::string> fields;
    std::string weight;
    std::optional<std::string> family, fallback, supportRule;
    std::vector<std::string> moves, methods, configurations;
    std::map<std::string, std::optional<std::string>> paper;  // supported, null, contrary
    std::optional<double> margin;
    bool confirmatory = false;
};

struct FreezeLoad {
    std::vector<FreezeEntry> entries;                  // file order (first `## Exx` position, last text wins)
    std::map<std::string, std::string> index;          // Index hashes by id (last row wins)
    const FreezeEntry* find(const std::string& id) const;
};

// Throws EvidenceError(kExitIo) when the experiments file is unreadable.
FreezeLoad loadFreezeEntries(const fs::path& root);
std::optional<double> marginOf(const std::optional<std::string>& text);
std::vector<std::string> entryFamilyProblems(const FreezeEntry& e);
std::optional<std::string> entryMarginProblem(const FreezeEntry& e);
mg::Json multiplicityRegistry(const FreezeLoad& l);
std::string multiplicityText(const mg::Json& reg);

// freeze.read_frozen (nullopt when absent; invalid JSON exits 5), freeze.rules_sha256, freeze.registry_problems.
std::optional<mg::Json> readFrozen(const fs::path& root);
std::optional<std::string> claimRulesSha256(const fs::path& root);
std::vector<std::string> multiplicityProblems(const fs::path& root, const mg::Json& frozen, const FreezeLoad& l);

// freeze.check: problems in freeze.py's order and wording (empty when frozen: OK).
std::vector<std::string> freezeCheck(const fs::path& root, std::size_t* entryCount = nullptr);

struct FreezeWrite {
    int exit = 0;                       // 0 or 7 (refused: nothing written)
    std::vector<std::string> messages;  // freeze.py's messages, or its single refusal line
};
FreezeWrite freezeWrite(const fs::path& root, std::size_t* entryCount = nullptr);

// freeze.result_p_problems(result, entry, registry). Objects are walked in key order (mg::Json maps): results the
// pipeline writes are sorted, so their read-back order equals Python's (research D3).
// Narrowing of the catalog-arm exemption by chore C30(a) is pending on main: this port keeps today's rule.
std::vector<std::string> resultPProblems(const mg::Json& result, const std::string& entryId, const mg::Json& registry);

}  // namespace mgevidence
