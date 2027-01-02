#pragma once
// MG-3703: the all-metrics batch table behind `studio metrics batch`. One row per listed song file, one value column and
// one status column per registered metric, the file sha256 and a scorer digest. Every value is the one `midigenesis
// analyze FILE --all [--melody-track NAME]` reports, written with the same number writer: this unit only reports, it
// changes no metric. Values are diagnostics, never quality judgements. Qt-free; file reads only (the song loader).
// Contract: specs/3703-mg-3703-studio-metrics-batch/contracts/cli.md.
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/core/result.h"
#include "midigenesis/midi/smf.h"

namespace mg::analysis {

inline constexpr const char* kMetricsBatchSchema = "mg.metrics_batch.v1";
inline constexpr const char* kMetricsBatchSummarySchema = "mg.metrics_batch.summary.v1";
inline constexpr int kMetricsBatchMaxJobs = 16;

// The song loader of `midigenesis analyze` (and every command that takes FILE.mid|FILE.mgproj|song text|MusicXML): .mgproj
// projects, song text, MusicXML scores, else a MIDI file completed with theory::completeOpenedSong. Loader notes and
// remarks go to `notes`, one line each; MG-2742: with `warnings`, every other import warning of a MIDI file goes there, one
// `warning ...` line each, as `midigenesis validate` prints it. Errors keep the loaders' codes (io.* when the file cannot be read).
// MG-4724: `reading` is the role reading of a MIDI file (program_v1 unless the caller names program_v2).
// MG-4868: `keepFileSounds` is for `midigenesis export` only; every analysis reads without it.
Result<Composition> openSongForAnalysis(const std::string& path, std::ostream& notes, std::ostream* warnings = nullptr,
                                        midi::RoleReading reading = midi::RoleReading::ProgramV1, bool keepFileSounds = false);

// The --melody-track rule of `analyze`: the one sounding pitched (not drums/percussion) track named `name`; nullopt with
// `why` set when the name is empty, absent, ambiguous or names an empty or unpitched track.
const Track* melodyTrackByName(const Composition& c, const std::string& name, std::string* why = nullptr);

// MG-3703 clarification (lead 2026-12-18, for files with empty or shared track names): a lead map value `#N` (N decimal,
// up to 6 digits) names the track at index N of Composition::tracks as the song opens (format 0 files split per channel;
// the index MG-3704 lakh-select writes as lead_track). nullopt for any other value (a track name).
std::optional<std::size_t> leadTrackIndex(const std::string& value);
// The --melody-track rule applied to the track at `index`: nullptr with `why` set when the index is out of range or names
// an empty, drums or percussion track.
const Track* melodyTrackByIndex(const Composition& c, std::size_t index, std::string* why = nullptr);

struct BatchEntry {
    std::string text;            // the entry as written in the list (the table's `file` cell)
    std::filesystem::path path;  // resolved against the list file's folder
};

// LIST text: blank lines and lines starting with '#' skipped; the path is the text before the first tab; trailing CRs
// are removed. Errors: metrics_batch.empty_list, metrics_batch.duplicate_entry.
Result<std::vector<BatchEntry>> parseBatchList(std::string_view text, const std::filesystem::path& listFolder);

// MAP text: `entry<TAB>track name` lines (same comment rules); every entry must be in `entries`, once, with a non-empty
// track name. Errors: metrics_batch.map_line, metrics_batch.map_unknown_entry, metrics_batch.map_duplicate.
Result<std::map<std::string, std::string>> parseLeadMap(std::string_view text, const std::vector<BatchEntry>& entries);

struct BatchRow {
    std::string file;       // entry as written
    std::string sha256;     // lowercase hex of the file bytes; empty when unreadable
    std::string leadTrack;  // empty when unmapped
    std::string status;     // "ok" or "error: io|parse|melody-track: <message>"
    std::vector<std::optional<std::string>> values;  // registry order; number text, nullopt when unknown or not scored
    std::vector<std::string> statuses;               // "known" | the unknown explanation | "not scored"
    std::string leadState;  // MG-3044: "" (no lead value) | mapped | no_match | invalid | not_looked_up
    bool ok() const { return status == "ok"; }
};

// MG-3044: the lead lookup of one map value. "mapped" (one sounding pitched track), "no_match" (no track has exactly that
// name; a `#N` value is never no_match) or "invalid" (a shared name, or an empty, drum or percussion track, or a `#N`
// that fails). `why` gets the existing --melody-track / `#N` reason.
struct LeadLookup {
    std::string state;
    const Track* track = nullptr;
};
LeadLookup leadLookup(const Composition& c, const std::string& value, std::string* why);

// MG-3044: the counts of the rows' lead states (mapped, missing = an ok row without a lead value, no_match, invalid,
// not_looked_up); every key is present.
std::map<std::string, std::uint64_t> leadStateCounts(const std::vector<BatchRow>& rows);

// Scores one file: exactly the values of `analyze FILE --all` (with `--melody-track leadTrack` when it is not empty; a
// `#N` value applies the same rule to the track at index N).
BatchRow scoreBatchEntry(const BatchEntry& entry, const std::string& leadTrack);

// Scores every entry on `jobs` threads (1..kMetricsBatchMaxJobs); rows in list order, the same for every `jobs`.
std::vector<BatchRow> scoreBatch(const std::vector<BatchEntry>& entries, const std::map<std::string, std::string>& leads, int jobs);

// sha256 of the schema, this build's source commit and engine version, and every registered metric's id, version, family and kind.
std::string metricsBatchScorerSha256();

// The tab-separated table (header and one line per row, '\n' line ends; tab, CR and LF inside a cell become spaces).
std::string metricsBatchTable(const std::vector<BatchRow>& rows, const std::string& scorerSha256);

// MG-2998: the per-metric coverage report of a batch (`--coverage FILE`, schema mg.metrics_batch.coverage/1). Each row
// (a song, or a window in drum-part window mode) counts once per registered metric: eligible (a known value), missing
// (scored, value unknown; its explanation tallied) or not scored (the row failed). The failure condition is the
// registry's recorded unknown condition, verbatim. Read-only over the rows: the table is unchanged.
inline constexpr const char* kMetricsBatchCoverageSchema = "mg.metrics_batch.coverage/1";
struct CoverageLine {
    std::string metric;
    std::uint64_t eligible = 0, missing = 0, notScored = 0;
    std::string failureCondition, topReason;  // topReason: the most frequent explanation, "" when missing is 0
    // (explanations that differ only in their numbers count as one, shown as the smallest; ties by the smaller text)
    std::uint64_t topReasonCount = 0;
};
std::vector<CoverageLine> metricsBatchCoverage(const std::vector<const BatchRow*>& rows);
std::string metricsBatchCoverageText(const std::vector<CoverageLine>& lines, const std::string& scorerSha256, std::uint64_t rows,
                                     std::string_view unit, const std::string& table);  // the table's bytes: the header names their SHA-256
// Refuses a report whose lines do not follow the registry order one per metric, whose counts do not add up to the row
// count or disagree with a recount from the rows, or whose failure condition is blank or not the registry's.
Status validateCoverage(const std::vector<CoverageLine>& lines, const std::vector<const BatchRow*>& rows);

// ---------------------------------------------------------------- MG-3708 drum-part mode
// Contract: specs/3708-mg-3708-groove-drum-reference/contracts/batch-part-mode.md. Reporting only: the extract is scored
// by the same registry call `analyze --all` makes, so a row equals `analyze --all` on the extract saved as a project.

inline constexpr int kMetricsBatchMaxWindowBars = 64;

// A drum-note map: FROM pitch -> TO pitch, or nullopt to drop the note. Unlisted pitches are kept.
struct DrumMap {
    std::map<int, std::optional<int>> to;
    std::string sha256;  // of the file bytes as read
};
// MAP text: `FROM<TAB>TO` lines, pitches 0..127 written as plain decimals, TO empty or `-` = drop; blank and '#' lines
// skipped, trailing CRs removed. Errors: metrics_batch.drum_map_line (names the line), metrics_batch.drum_map_duplicate.
Result<DrumMap> parseDrumMap(std::string_view text);

// The drum-part rule: channel index 9 (GM channel 10) or role Drums or Percussion.
bool isDrumTrack(const Track& t);
// The song with only its drum tracks (song order); chords and motifs removed; tempo, meter, key, sections, metadata kept.
Composition drumPart(const Composition& c);
// Moves or drops the notes of every track by `map`; returns the number of notes dropped.
std::size_t applyDrumMap(Composition& c, const DrumMap& map);
// The song length in bars for windows: the bar of the last note onset plus one; 0 without notes.
int onsetBars(const Composition& c);
// Bars [startBar, startBar + bars) as a song of its own starting at bar 0: tempo, meter and key in force at the start
// moved to the start, later changes inside shifted; notes and controls by tick inside, durations cut at the end;
// sections overlapping cut and shifted.
Composition cutBars(const Composition& c, int startBar, int bars);

struct PartOptions {
    bool drums = false;                 // --part drums
    std::optional<DrumMap> map;         // --drum-map
    std::optional<int> windowBars;      // --window-bars
};

// One part-mode extract: the whole drum part (window nullopt) or one window.
struct PartExtract {
    std::optional<std::size_t> window;
    std::optional<int> windowStartBar;
    Composition song;
    std::size_t notes = 0;
    std::size_t droppedNotes = 0;
};
struct PartExtracts {
    std::vector<PartExtract> extracts;
    std::size_t partialWindowsSkipped = 0;
    std::string failure;  // non-empty: "error: drum-part|window: ..." (extracts empty)
};
// The extracts the batch scores for one opened song under `options` (options.drums must be true).
PartExtracts partExtracts(const Composition& song, const PartOptions& options);

struct PartRow {
    BatchRow row;
    std::optional<std::size_t> window;
    std::optional<int> windowStartBar;
    std::size_t notes = 0;
    std::size_t droppedNotes = 0;
};
struct PartFileRows {
    std::vector<PartRow> rows;
    std::size_t partialWindowsSkipped = 0;
};
// Scores one file in part mode: one row per extract, or one failed row.
PartFileRows scoreBatchEntryPart(const BatchEntry& entry, const PartOptions& options);
// Every entry on `jobs` threads; rows in list then window order, the same for every `jobs`.
std::vector<PartFileRows> scoreBatchPart(const std::vector<BatchEntry>& entries, const PartOptions& options, int jobs);
// The part-mode table: MG-3703's columns with `part window window_start_bar notes dropped_notes` before row_status.
std::string metricsBatchPartTable(const std::vector<PartFileRows>& files, const std::string& scorerSha256);

}  // namespace mg::analysis
