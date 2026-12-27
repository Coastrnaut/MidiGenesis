#pragma once
// MG-3680: re-proof of prototype factory songs and title steps on the gated build. A plan (mg.factory.reprove.plan/1)
// lists song folders (MG-3659 records with MG-3657 attempts) and title steps (chart, MIDI, mg.binding/1 record). Songs: the
// post-step computation (computeAttempt) runs again in memory on each archived reply; steps: the MIDI is built again from
// the chart and the binding checked, and a fresh accept.py verdict, when given, is compared with the archived one. Numbers
// match within 1e-12 relative to their size, everything else exactly; otherwise the result is quarantined with the
// differences. Each result names the made, scored and re-proving builds and keeps its source's purpose. No model call,
// network or child process; nothing is written except the report (mg.factory.reprove/1). Qt-free.
// Spec: specs/3680-mg-3680-gated-reproof/.
// Amendment 001 (specs/3680-mg-3680-gated-reproof/amendments/001/, handoff actions 26-27): kind `reexport` rebuilds a
// credited V2 chart sheet with its V1 credit on this build and compares it with the archived V2 MIDI (hashes, conductor,
// tracks, ordered events, controls; reprove.reexport_differs), keeping the re-export as reexport/<id>.mid in the report
// folder; kind `record` gives a census row with nothing to re-prove its disposition (reprove.not_reprovable). Any item
// may carry census labels and historical maker/scorer text; the report counts results per label and the run writes
// census.tsv (one row per result) beside reprove.json. The re-proof only reports: no score, verdict or song changes.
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
// Amendment 001: the census labels of the handoff's action 27, and the census file written beside the report.
inline constexpr const char* kReproveCensusLabels[] = {"invalid", "pending", "revoked", "copy", "broad", "mismatch", "historical", "cited"};
inline constexpr const char* kReproveCensusFile = "census.tsv";
// Amendment 001, lead addition (US4): item kind `harness` re-proves a harness song folder (chart source, delivered MIDI,
// prompt; no song record). It checks files and listed hashes (reprove.harness_missing, reprove.harness_hash), then re-judges
// the source in memory with computeAttempt under the archived rule set (default judge-400) and the current one (default
// judge-strict); the archived-rules MIDI must equal the archived MIDI (reprove.midi_differs) and a listed archived judgement
// must agree (reprove.decision_differs); a rule change is disclosed and never quarantines. Plan field `harness_lists`
// [{file, dialect}] turns the rows of tab-separated folder lists into items (harness or reexport). Folders are only read.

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

// MG-4847: what a report says beside the differences of a song that was checked with a key map before records named the rule for its
// lanes (sound.lane_rules): the newer rule can be the reason. "" for a marked record, and when nothing of `sound` differs.
std::string olderLaneRulesNote(const Json& archivedPost, const Comparison& cmp);

// MG-3676 amendment 001: the known versions of accept.py's verdict rules, by the code_sha256 that a verdict's
// rule_hashes record for rule 128-142 (and chain_revoked where it is known). Each version is separate, never an
// equivalent of another: a verdict keeps the stamp and version it was judged under, and a re-proof under a later
// version is a different version (its rule_hashes still differ as a decision difference). Counts are reported per version.
struct RuleVersion {
    const char* name;
    const char* rule128to142;  // sha256 of rule 128-142's functions
    const char* chainRevoked;  // sha256 of rule chain_revoked's functions, or nullptr when not recorded
};
inline constexpr RuleVersion kRuleVersions[] = {
    {"pre-MG-3678", "851e406cad382b7b13d5083e9a57fe3a31fe60dc9c4d533d6b43288da71e833e", nullptr},
    {"MG-3678", "47f9e17ca0574006e2f98a02639c2abd5059c150b80143d6585d3e135c7f3269",
     "c06bf6c92f8f96b33273bbbc1beb0ccf1a5531c4c0a174273bce8f5af7619cc3"},
    {"MG-3676", "6e6dd77c264273f8e206ed13fb0420410d150626808c32e0553ebff0b8e85653",
     "638b614750ffa35d8f7bb70311e14b4b54671995e93610fb3b740608453f0fe6"},
    // MG-3628 amendment 006 (T014): below-floor velocity cells cleared only by an exact receipt match.
    {"MG-3628", "ddf3b79d40f18f7f12f1dc5ebbcf624508adbfa8a82bddae35e5c4dbcf9b7e6c",
     "8ab51a768e3c70bf9ce8434eb7368ddd6811223fd10ea3c4ae709be1c0336b14"},
};
// The version of an accept.py verdict: a name from kRuleVersions, "unknown" when its hashes match none, or "none" when
// it records no rule_hashes rule list.
std::string ruleVersionOf(const Json& verdict);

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

// MG-3686: the provenance part of one re-proved song attempt, added to its result (and its codes). With a parent chart
// sha256 (a song made from a parent), parentProvenance must name a record that credits it, else
// reprove.parent_provenance. The attempt folder's provenance.json, when present, must credit chartSha (and midiSha when
// not empty), else reprove.provenance_mismatch; without one the result reads provenance "absent" (no code).
void addAttemptProvenance(const std::string& attemptDir, const std::string& chartSha, const std::string& midiSha,
                          const std::string& parentChartSha, const std::string& parentProvenance, Json& result);

}  // namespace mg::orch::factory
