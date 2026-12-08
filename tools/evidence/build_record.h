// The evidence-build record checks of scripts/experiments/evidence.py (MG-916, Round 7 G6): `build-check record|
// after-products|configurations` and the check-only precondition verdict of `build-freeze`. Outcomes, problem texts and
// exit classes are evidence.py's; the build, rebuild and rehearse paths stay in evidence.py (research D1).
#pragma once
#include "files.h"
#include "midigenesis/core/json.h"
#include <string>
#include <vector>

namespace mgevidence {

inline constexpr const char* kBuildCheckSchema = "mg.evidence.build_check/1";
inline constexpr const char* kBuildFreezeSchema = "midigenesis.r6.evidence_build_freeze.v1";
inline constexpr const char* kBuildRecordSchema = "midigenesis.r6.evidence_build.v1";
inline constexpr const char* kPreconditionsFile = "docs/lab/engineering/rounds/round6/evidence-build-preconditions.json";
inline constexpr const char* kPreconditionsSchema = "midigenesis.r6.evidence_build_preconditions.v1";
inline constexpr const char* kParserInputsFile = "docs/lab/engineering/rounds/round6/parser-inputs.json";
inline constexpr const char* kLedgerFile = ".autonomy/ledger.json";
inline constexpr const char* kEvidenceRoot = "out/r6-evidence";

bool buildInput(const std::string& path);                // evidence.build_input
std::vector<std::string> recordProblems(const mg::Json& rec);  // evidence.record_problems

// evidence.build_check: {check, outcome, problems}. Throws EvidenceError 5 (record not JSON, ledger shape), 3 (ledger
// missing, not a git checkout).
mg::Json buildCheck(const fs::path& root, const std::string& which);
// evidence.build_freeze with --check-only: {schema, commit, outcome, problems[, checked, parser_inputs]}. Throws
// EvidenceError 2 when `rev` is not a commit.
mg::Json buildFreezeCheckOnly(const fs::path& root, const std::string& rev);

}  // namespace mgevidence
