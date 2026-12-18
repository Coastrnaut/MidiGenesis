#pragma once
// MG-3686: per-parent provenance records (specs/3686-mg-3686-factory-parent-provenance/contracts/provenance.md).
// Decision 228(d) split:
// - the forward record (mg.provenance.forward/1) is written for every factory attempt and every later step;
// - the historical V1->V2 record (mg.provenance.historical/1) is built only from existing files and their hashes.
// Nothing is invented: a value no file gives is "unknown" and its field is listed. Qt-free and offline.
#include <optional>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::orch::provenance {

inline constexpr const char* kForwardSchema = "mg.provenance.forward/1";
inline constexpr const char* kHistoricalSchema = "mg.provenance.historical/1";
inline constexpr const char* kUnknown = "unknown";
// The makers statement of the historical record (decisions 228d/228e; R10-1 as refined in reframe-mgchart-study2.md).
// It changes only by a later owner decision.
extern const char* const kMakersStatement;

// The record's seal: sha256 of its canonical dump without the "sha256" field.
std::string seal(const Json& record);
// Returns the record with "sha256" set to its seal.
Json sealed(Json record);

struct ForwardInput {
    std::string replyPath;  // the posted reply; the runner's record.json beside it and the run pin three folders up are read
    std::string replySha;   // sha256 of the posted reply bytes
    std::string chartSha;   // the attempt's chart
    std::string midiSha;    // the attempt's MIDI ("" when none was built)
    std::string credit;     // the MIDI's credit text
    std::string kind;       // first | join | repair | hand | rebuild
    std::string parentChartSha;                   // a song made from a parent ("" when none)
    std::optional<std::string> parentRecordSha;   // later attempts: the parent attempt's record seal (or "unknown")
};
// The forward record of one factory attempt: cohort "factory" for kind first, else "step" (linked to the parent
// attempt's record). The result is sealed.
Json buildForward(const ForwardInput& in);

// MG-3674 amendment 002: the forward record of a conformance fixture that never sends (cohort conformance, operation
// "nollm run", send null). `conformance` holds the run's hashes. The result is sealed.
struct ConformanceInput {
    std::string fixture;   // the fixture id (the record's title)
    std::string chartSha;  // the fixture chart
    std::string midiSha;   // the product's export ("" when none)
    Json conformance;      // {outcomes_sha256, run_sha256, report_sha256}
};
Json buildConformance(const ConformanceInput& in);
// A step record made from a parent record. Errors: provenance_changed (the parent's seal is wrong),
// provenance_mismatch (the before chart or MIDI is not the parent's credited pair), provenance.usage.
Result<Json> buildStep(const Json& parentRecord, const std::string& operation, const std::string& beforeChartSha,
                       const std::string& afterChartSha, const std::string& beforeMidiSha, const std::string& afterMidiSha);

struct CheckResult {
    std::string code;  // ok | provenance_changed | provenance_mismatch | provenance_chain
    std::string message;
    bool ok() const { return code == "ok"; }
};
// Checks a record against a chart (and optionally MIDI) sha256 and, when given, the parent record it names.
CheckResult checkRecord(const Json& record, const std::string& chartSha, const std::string& midiSha = std::string(),
                        const Json* parentRecord = nullptr);

// The historical V1->V2 record from an inventory TSV (title, v1_chart, v1_midi, v2_chart, v2_midi, submission; paths
// relative to the inventory's folder; empty cells allowed; '#' lines and a "title" header skipped). Errors:
// provenance.usage (a malformed row or duplicate title), provenance.io, factory.holdout_path.
Result<Json> buildHistorical(const std::string& inventoryPath);

}  // namespace mg::orch::provenance
