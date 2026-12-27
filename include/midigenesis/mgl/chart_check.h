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
// mgchart-check/1 (MG-3593) and /2 (MG-3599, version-2 charts) became /3 and /4 with the MG-3620 reader diagnostics.
// /3 (version 1), /4 (MG-3599, version 2) and /6 (CHART 3, MG-3620 step 2 and MG-3695); MG-4253 gave a chart whose drum row
// it fills /7, /8 and /9. MG-4187 adds seven notes (chart.note.over_kit, chart.note.layer_skipped, chart.mark.exact_ignored,
// chart.option.len_unused, chart.option.copy_unused, chart.swing.compound_metre, chart.velocity.late_at): the finding list
// changes, so every chart is checked under /10, /11 and /12, or /13, /14 and /15 when a drum row is filled. Notes change no
// count of errors or warnings, no exit code and no --strict-warnings result, and stored results are not rewritten.
// MG-4221 adds the note chart.note.louder_hit_lost and reads the header line `HITS louder`: /16, /17 and /18, or /19, /20 and
// /21 when a drum row is filled. Again only a note.
inline constexpr const char* kCheckRules = "mgchart-check/16";
inline constexpr const char* kCheckRulesV2 = "mgchart-check/17";  // MG-3599: version-2 charts (CHORDS codes, chord fit)
inline constexpr const char* kCheckRulesV3 = "mgchart-check/18";
inline constexpr const char* kCheckRulesFilled = "mgchart-check/19";
inline constexpr const char* kCheckRulesFilledV2 = "mgchart-check/20";
inline constexpr const char* kCheckRulesFilledV3 = "mgchart-check/21";
// MG-4187: every version a record may name, with what it reads. A record is re-proved by its own version.
struct CheckRulesVersion {
    const char* id;
    int chartVersion;    // 1, 2 or 3 (CHART 3 and later)
    bool fillsDrumRows;  // MG-4253: a drum row that stops inside a bar was filled with rests
    bool marks;          // MG-4187: the notes on marks and options that change nothing
    bool hits;           // MG-4221: the note on a lost louder drum hit, and the header line `HITS louder` is read (only with marks)
};
const std::vector<CheckRulesVersion>& checkRulesVersions();  // the eighteen versions, oldest first
const CheckRulesVersion* findCheckRules(std::string_view id);  // nullptr for an id this build does not know
bool rulesFillDrumRows(std::string_view rules);                // false for an unknown id: callers refuse those by name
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
    bool wholeDrumRows = false;                       // MG-4253: ReadOptions::wholeDrumRows
    bool marks = true;                                // MG-4187: false checks as before it (a record of /3 to /9)
    bool hits = true;                                 // MG-4221: false checks and reads as before it (a record of /3 to /15)
};

struct CheckSummary {
    int patterns = 0, sections = 0, bars = 0;
    std::vector<std::string> lanesUsed;  // lanes with at least one note, in track order
    bool finished = false;               // END OF SONG seen
    int sectionsWithChords = 0;          // MG-3599, version 2 only: sections with a CHORDS line
    int chordFitObserved = 0;            // MG-3599, version 2 only: section and bass-lane pairs with a chord-fit note
};

// MG-4188: one entry per unplayed-control code among a check's findings (isUnplayedControlCode), in the order the codes
// first appear: the lines it was found on and what it concerns, counted from the document. The factory's song record
// and the run's summary show these; they never refuse, hold or change anything.
struct UnplayedCount {
    std::string code;
    std::vector<int> lines;  // sorted, unique
    int count = 0;
    std::string unit;        // "notes" (written notes the remark concerns) | "controls" (control codes, an @ on rests)
    std::string message() const;  // "<count> <unit> on line(s) <l1>, <l2>"; no chart text (texts elsewhere: "<code>: " + message)
};

struct ChartCheck {
    Dialect dialect = Dialect::Industrial;
    int version = 1;  // MG-3599: the chart's dialect version; version-2 output adds dialect_version and the chord summary
    std::vector<FilledRow> filledRows;  // MG-4253: drum rows filled with rests
    bool newDrumRule = false;           // MG-4253: ChartDocument::newDrumRule
    bool marks = true;                  // MG-4187: CheckOptions::marks
    bool hits = true;                   // MG-4221: CheckOptions::hits, never without marks
    const char* rules() const;          // the version of the check's rules that applies to this chart
    std::vector<Diagnostic> findings;  // in order: reading, expansion, then the check's own (lane hook)
    int errors = 0, warnings = 0, notes = 0;
    bool accepted = false;               // no error
    std::string range = "unassessed";    // assessed | partial | unassessed
    std::string laneManifestVersion, kitRevision;  // empty without a manifest
    CheckSummary summary;
    std::vector<UnplayedCount> unplayed;  // MG-4188: empty when no finding is an unplayed control
};

// Reads, expands and checks. Never fails: a fatal reading is chart.fatal, an expansion stop is its chart.expand.* code.
ChartCheck checkChart(std::string_view text, Dialect dialect, const CheckOptions& options = {});
// The result object both surfaces return (schema mg.chart.check/1).
Json checkJson(const ChartCheck& check);
std::string firstErrorText(const ChartCheck& check);  // "<code>@<line>" of the first error, "" when accepted

// ---------------- reader diagnostics (MG-3620 step 1, specs/3620-mg-3620-reader-diagnostics) ----------------
// Lines the reader silently drops or reads differently from the format sheets. Codes: chart.control.outside,
// chart.control.ramp_past_end, chart.velocity.not_carried, chart.velocity.rest_only, chart.mark.short_ignored,
// chart.number.plus_sign (warning where accepted, error where the reader already refuses it) and chart.dialect.funk_only
// (error, industrial, only on lines the reader already refuses). CHART 3 charts (step 2) get chart.control.outside and
// chart.clear.open_end only; the other codes describe meanings CHART 3 changed. Every message starts with "line N: ". Reads the
// finished document (after expansion, so doc.problems holds the reading errors); changes nothing.
// MG-4187: with `marks` the notes on marks and options that change nothing (chart.mark.exact_ignored, chart.option.len_unused,
// chart.option.copy_unused, chart.swing.compound_metre, chart.velocity.late_at); without, the list as before MG-4187.
std::vector<Diagnostic> readerDiagnostics(const ChartDocument& doc, bool marks = true);
// MG-4187: the seven codes it adds (the five above and the expander's chart.note.over_kit and chart.note.layer_skipped), and
// MG-4221's chart.note.louder_hit_lost: the notes that the check rules before /10 did not make
bool isMarksNoteCode(std::string_view code);
// Appends the warnings to `findings` and puts each error in place of the generic reading error(s) on its line.
void mergeReaderDiagnostics(const std::vector<Diagnostic>& diags, std::vector<Diagnostic>& findings);
// The text form judges route on: "<severity> <code>: <message>", e.g. "warning chart.control.outside: line 8: ...".
std::string diagnosticLine(const Diagnostic& d);

// MG-3742: "unplayed authored controls": reader warnings whose code says an authored mark is never carried into the MIDI.
// The fixed list, in report order: chart.control.outside, chart.control.ramp_past_end, chart.velocity.not_carried,
// chart.velocity.rest_only, chart.mark.short_ignored. The chart export's summary and `chart lint` both count with this.
const std::vector<std::string>& unplayedControlCodes();
bool isUnplayedControlCode(std::string_view code);
// MG-4188: one sentence for a person about what the mark does not do and what to write instead; "" for any other code.
std::string unplayedControlSentence(std::string_view code);
// The warnings of `diags` with an unplayed-control code, sorted by line, then by the code's place in the list.
std::vector<Diagnostic> unplayedControls(const std::vector<Diagnostic>& diags);

// ---------------- corpus (FR-007) ----------------
struct CheckSide {
    std::string state;  // checked | missing
    int errors = 0, warnings = 0, notes = 0;
    // MG-4187 (lead, 23 December): on a CHART 1 chart the notes of isMarksNoteCode are counted here and not in `notes`, so the
    // table of a version-1 corpus keeps its bytes and its hash; check-corpus names their sum in marks_notes
    int marksNotes = 0;
    bool accepted = false;
    std::string rules = kCheckRules;  // the version its check used (MG-4187: ChartCheck::rules(), so CHART 2 and 3 name theirs)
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
    int rawMarksNotes = 0, sourceMarksNotes = 0;  // MG-4187: CheckSide::marksNotes summed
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
// MG-4187 FR-014: the rules a row was checked under (its table cell): the checked side's id, the source's when only the source
// filled a drum row, kCheckRules when neither side was read.
std::string checkCorpusRowRules(const CheckCorpusRow& row);
// MG-4187 FR-014: the rules of a run. `rules`: the one id every row used; for rows of one chart version with different ids, that
// version's filled id; "mixed" for rows of several chart versions. `used`: only for rows of several chart versions, every id
// that occurs, oldest first; empty otherwise, so such a run's JSON keeps the bytes it had before MG-4187 apart from the ids.
struct CheckCorpusRules {
    std::string rules;
    std::vector<std::string> used;
};
CheckCorpusRules checkCorpusRules(const CheckCorpusRun& run);

}  // namespace mg::chart
