#pragma once
// MG-3593 (design v2 F1, owner decision 99): chart_check, the read-only check of MG Chart text. One implementation for
// the studio (`studio chart check`, `studio chart check-corpus`) and MCP (`chart.check`): both return checkJson of the
// same ChartCheck, so the two surfaces cannot differ. Reads text only: no file, network, provider or mutation. Qt-free.
// Spec: specs/3593-mg-3593-chart-check/.
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_corpus.h"

namespace mg::chart {

// The check's codes and severities (chart_codes.cpp) and the finding list; a change gets a new version.
inline constexpr const char* kCheckRules = "mgchart-check/1";
inline constexpr const char* kCheckSchema = "mg.chart.check/1";
inline constexpr std::size_t kMaxListedFindings = 500;

// ---------------- lane manifest hook (FR-004) ----------------
// What the loaded kit can play on one lane. Each field is optional: an absent field is unknown, and unknown is never a
// pass and never a fault. MG-3591's lane wiring supplies the manifest (stable lane ids, kit revision); until then
// callers pass none and the range is "unassessed".
struct LaneCapability {
    std::string lane;                                       // the dialect's lane code ("BASS", "GTL", ...)
    std::optional<int> low, high;                           // lowest and highest playable MIDI pitch
    std::optional<std::vector<std::string>> articulations;  // voices the kit plays (main mute open large small far)
};
struct LaneManifest {
    std::string version;      // manifest format version, for example "mg.lane-manifest/1"
    std::string kitRevision;  // the kit the capabilities were read from
    std::vector<LaneCapability> lanes;
    const LaneCapability* find(std::string_view lane) const;
};

struct CheckOptions {
    const LaneManifest* lanes = nullptr;  // none: range and articulation "unassessed"
};

struct CheckSummary {
    int patterns = 0, sections = 0, bars = 0;
    std::vector<std::string> lanesUsed;  // lanes with at least one note, in track order
    bool finished = false;               // END OF SONG seen
};

struct ChartCheck {
    Dialect dialect = Dialect::Industrial;
    std::vector<Diagnostic> findings;  // in order: reading, expansion, then the check's own (lane hook)
    int errors = 0, warnings = 0, notes = 0;
    bool accepted = false;               // no error
    std::string range = "unassessed";    // assessed | partial | unassessed
    std::string laneManifestVersion, kitRevision;  // empty without a manifest
    CheckSummary summary;
};

// Reads, expands and checks. Never fails: a fatal reading is chart.fatal, an expansion stop is its chart.expand.* code.
ChartCheck checkChart(std::string_view text, Dialect dialect, const CheckOptions& options = {});
// The result object both surfaces return (schema mg.chart.check/1).
Json checkJson(const ChartCheck& check);
std::string firstErrorText(const ChartCheck& check);  // "<code>@<line>" of the first error, "" when accepted

// ---------------- corpus (FR-007) ----------------
struct CheckSide {
    std::string state;  // checked | missing
    int errors = 0, warnings = 0, notes = 0;
    bool accepted = false;
    std::string firstError;          // <code>@<line>
    std::vector<std::string> codes;  // distinct error codes, sorted
};
struct CheckCorpusRow {
    std::string id, dialect, rawFrom, group;  // group: industrial-001-014 | industrial-015-200 | funk
    bool rawEqualsSource = false;
    CheckSide raw, source;
};
struct CheckTotals {
    int songs = 0, rawChecked = 0, rawAccepted = 0, sourceChecked = 0, sourceAccepted = 0, rawEqualsSource = 0;
    std::map<std::string, int> rawCodes, sourceCodes;  // songs with each error code
};
struct CheckCorpusRun {
    std::vector<CheckCorpusRow> rows;
    // industrial, industrial-001-014, industrial-015-200, funk, raw_from=source, all
    std::map<std::string, CheckTotals> totals;
};
CheckCorpusRow checkCorpusSong(const CorpusManifestRow& row);
CheckCorpusRun runCheckCorpus(const std::vector<CorpusManifestRow>& rows);
std::string checkCorpusTableText(const CheckCorpusRun& run);
Json checkCorpusTotalsJson(const CheckCorpusRun& run);

}  // namespace mg::chart
