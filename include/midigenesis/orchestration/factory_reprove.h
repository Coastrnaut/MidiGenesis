#pragma once
// MG-3680: re-proof of prototype factory songs and title steps on the gated build. A plan (mg.factory.reprove.plan/1)
// lists song folders (MG-3659 records with MG-3657 attempts) and title steps (chart, MIDI, mg.binding/1 record). Songs: the
// post-step computation (computeAttempt) runs again in memory on each archived reply; steps: the MIDI is built again from
// the chart and the binding checked, and a fresh accept.py verdict, when given, is compared with the archived one. Numbers
// match within 1e-12 relative to their size, everything else exactly; otherwise the result is quarantined with the
// differences. Each result names the made, scored and re-proving builds and keeps its source's purpose. No model call,
// network or child process; nothing is written except the report (mg.factory.reprove/1). Qt-free.
// Spec: specs/3680-mg-3680-gated-reproof/.
#include <cstddef>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::orch::factory {

inline constexpr const char* kReprovePlanSchema = "mg.factory.reprove.plan/1";
inline constexpr const char* kReproveSchema = "mg.factory.reprove/1";
inline constexpr const char* kReproveFile = "reprove.json";
inline constexpr double kReproveTolerance = 1e-12;
inline constexpr std::size_t kReproveMaxItems = 10000;
inline constexpr std::size_t kReproveMaxPlanBytes = 16u * 1024u * 1024u;
inline constexpr std::size_t kReproveMaxDifferences = 200;

struct Difference {
    std::string path;  // JSON pointer
    std::string kind;  // score | decision | missing | extra
    Json archived, reproved;
};
struct Comparison {
    std::vector<Difference> differences;  // every difference, in walk order
    std::vector<Difference> drift;        // numbers that differ but match within tolerance (kind "drift"), disclosed
    bool scoreDiffers() const;
    bool decisionDiffers() const;  // decision, missing or extra
};
// Numbers match when |a - b| <= tolerance x max(1, |a|, |b|) (a nonzero difference that matches is drift); every other value, key set and list length exactly. Under
// a top-level "inputs" object, keys starting "catalogue:" are compared as the sorted list of their hashes
// (path "/inputs/catalogue:*").
Comparison compareRecords(const Json& archived, const Json& reproved, double tolerance = kReproveTolerance);

struct ReproveOptions {
    std::string plan;  // the plan file
    std::string out;   // the new report folder
    Json reprovedBy;   // {id: version@commit, program_sha256} of the running program
};
struct ReproveResult {
    Json report;  // mg.factory.reprove/1
    int reproved = 0, quarantined = 0, splits = 0;
};
// Errors: factory.usage (plan, items, output folder), factory.io, factory.holdout_path. A file named by one item that is
// missing or different quarantines that item (reprove.input_mismatch); the run goes on.
Result<ReproveResult> reprove(const ReproveOptions& options);

}  // namespace mg::orch::factory
