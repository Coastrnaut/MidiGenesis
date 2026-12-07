#pragma once
// MG-927 (Round 7 G5b): the MG-701 (R6-211) critique validation set generator and check, ported from
// scripts/experiments/validity.py (crit_generate, crit_one, crit_readme, crit_outputs, crit_statement_problems,
// crit_check). Labels come from how each statement is built (its class in the template list) and the stored facts,
// never from a checker: this module includes nothing of the critique checker, the critique fault code, the matcher or
// the splitter (governance.r7_generator_independence, research inventory review I3). Contract:
// specs/927-mg-927-studio-validity-critique-set/contracts/critique-set-cli.md. Qt-free, no I/O, deterministic.
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::analysis::critiqueset {

// Fixed repository-relative names the MG-701 manifest lists (data identity, never host paths).
inline constexpr const char* kSetDir = "tests/r6/critique/validation_set";
inline constexpr const char* kTemplatesPath = "scripts/experiments/critique_templates.json";
inline constexpr const char* kFactsPath = "tests/r6/critique/validation_set/facts.json";
inline constexpr const char* kStatementsPath = "tests/r6/critique/validation_set/statements.jsonl";
inline constexpr const char* kReadmePath = "tests/r6/critique/validation_set/README.md";
inline constexpr const char* kManifestPath = "tests/r6/critique/validation_set/manifest.json";
inline constexpr std::uint64_t kSeed = 20261203;  // SEED_FAMILY of validity.py

struct Outputs {
    std::string statements;  // statements.jsonl bytes
    std::string readme;      // README.md bytes
    std::string manifest;    // manifest.json bytes
    Json counts;             // {by_label, by_class}
    std::string setSha256;
    std::size_t statementCount = 0;
};

// The three files regenerated from the facts and template bytes (LF). Errors: critique_set.parse (input not JSON or
// wrong shape), critique_set.generate (an empty pool, 1,000 draws without a new text, an unknown template slot).
Result<Outputs> regenerate(std::string_view factsBytes, std::string_view templateBytes);

// Every problem of a set, in the Python wording and order of crit_check (without the AST import scan and the git
// freeze order, which governance.r7_generator_independence replaces). `data`: repository-relative path -> LF bytes of
// the four listed files and the manifest (a missing entry is a missing file). Errors: critique_set.parse
// (statements.jsonl, facts.json, the template list or manifest.json not JSON).
Result<std::vector<std::string>> check(const std::map<std::string, std::string>& data);

}  // namespace mg::analysis::critiqueset
