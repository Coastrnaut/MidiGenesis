#pragma once
// MG-3703: the all-metrics batch table behind `studio metrics batch`. One row per listed song file, one value column and
// one status column per registered metric, the file sha256 and a scorer digest. Every value is the one `midigenesis
// analyze FILE --all [--melody-track NAME]` reports, written with the same number writer: this unit only reports, it
// changes no metric. Values are diagnostics, never quality judgements. Qt-free; file reads only (the song loader).
// Contract: specs/3703-mg-3703-studio-metrics-batch/contracts/cli.md.
#include <cstddef>
#include <filesystem>
#include <map>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/core/result.h"

namespace mg::analysis {

inline constexpr const char* kMetricsBatchSchema = "mg.metrics_batch.v1";
inline constexpr const char* kMetricsBatchSummarySchema = "mg.metrics_batch.summary.v1";
inline constexpr int kMetricsBatchMaxJobs = 16;

// The song loader of `midigenesis analyze` (and every command that takes FILE.mid|FILE.mgproj|song text|MusicXML): .mgproj
// projects, song text, MusicXML scores, else a MIDI file completed with theory::completeOpenedSong. Loader notes and
// remarks go to `notes`, one line each. Errors keep the loaders' codes (io.* when the file cannot be read).
Result<Composition> openSongForAnalysis(const std::string& path, std::ostream& notes);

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
    bool ok() const { return status == "ok"; }
};

// Scores one file: exactly the values of `analyze FILE --all` (with `--melody-track leadTrack` when it is not empty; a
// `#N` value applies the same rule to the track at index N).
BatchRow scoreBatchEntry(const BatchEntry& entry, const std::string& leadTrack);

// Scores every entry on `jobs` threads (1..kMetricsBatchMaxJobs); rows in list order, the same for every `jobs`.
std::vector<BatchRow> scoreBatch(const std::vector<BatchEntry>& entries, const std::map<std::string, std::string>& leads, int jobs);

// sha256 of the schema, this build's source commit and engine version, and every registered metric's id, version, family and kind.
std::string metricsBatchScorerSha256();

// The tab-separated table (header and one line per row, '\n' line ends; tab, CR and LF inside a cell become spaces).
std::string metricsBatchTable(const std::vector<BatchRow>& rows, const std::string& scorerSha256);

}  // namespace mg::analysis
