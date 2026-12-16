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

#include "midigenesis/core/daw_layout.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_corpus.h"

namespace mg::chart {

// The check's codes and severities (chart_codes.cpp) and the finding list; a change gets a new version.
inline constexpr const char* kCheckRules = "mgchart-check/1";
inline constexpr const char* kCheckRulesV2 = "mgchart-check/2";  // MG-3599: version-2 charts (CHORDS codes, chord fit)
// MG-3599: the lanes the chord-fit observation reads (industrial BASS SUB SEQ, funk BASS SYNB).
std::vector<std::string> bassLanes(Dialect d);
inline constexpr const char* kCheckSchema = "mg.chart.check/1";
inline constexpr std::size_t kMaxListedFindings = 500;

// ---------------- lane manifest hook (FR-004) ----------------
// What the loaded kit can play on one lane. Each field is optional: an absent field is unknown, and unknown is never a
// pass and never a fault. Two sources plug in (MG-3591 wiring): a manifest whose lanes are named by lane reference, and a
// DAW lane layout (MG-3539, core/daw_layout.h) whose lane ranges reach the chart's lanes through the lane export's own
// part-to-lane rule (buildLaneSong). A reference is the dialect's lane code ("BASS"), else the MG-3580 rule on the
// chart's score (findLane: the track name when it is unique, or "id:<n>"); an ambiguous or unknown reference is a
// chart.lane.unresolved warning and leaves that lane unassessed.
struct LaneCapability {
    std::string lane;                                       // lane reference
    std::optional<int> low, high;                           // lowest and highest playable MIDI pitch
    std::optional<std::vector<std::string>> articulations;  // chart voices the kit plays (main mute open large small far)
};
struct LaneManifest {
    std::string version;      // manifest format version, for example "mg.lane-manifest/1"
    std::string kitRevision;  // the kit the capabilities were read from
    std::vector<LaneCapability> lanes;
    const LaneCapability* find(std::string_view lane) const;
};
// {"version"?, "kit_revision"?, "lanes": [{"lane", "low"?, "high"?, "articulations"?}]}, the shape of MCP chart.check's
// `lanes`/`kit_revision` inputs and of `studio chart check --lanes FILE`. Refusal: chart.check.lanes.
Result<LaneManifest> laneManifestFromJson(const Json& j);

struct CheckOptions {
    const LaneManifest* lanes = nullptr;              // none: no manifest
    const exporter::LaneLayout* layout = nullptr;     // none: no layout; without both, range is "unassessed"
};

struct CheckSummary {
    int patterns = 0, sections = 0, bars = 0;
    std::vector<std::string> lanesUsed;  // lanes with at least one note, in track order
    bool finished = false;               // END OF SONG seen
    int sectionsWithChords = 0;          // MG-3599, version 2 only: sections with a CHORDS line
    int chordFitObserved = 0;            // MG-3599, version 2 only: section and bass-lane pairs with a chord-fit note
};

struct ChartCheck {
    Dialect dialect = Dialect::Industrial;
    int version = 1;  // MG-3599: the chart's dialect version; version-2 output adds dialect_version and the chord summary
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
