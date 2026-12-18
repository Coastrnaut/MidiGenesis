// MG-3704: Lakh MIDI Dataset corpus selection and counts-only summary (specs/3704-mg-3704-lakh-metric-scoring).
// Pure functions over bytes and text; lakh_commands.cpp does the file I/O. Statistics only: nothing here writes a
// dataset file, and the summary never holds a path, md5, track id or artist. Portable standard C++, Qt-free.
#pragma once

#include "midigenesis/core/json.h"

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace mgevidence::lakh {

// The validity facts of one MIDI file (FR-004..FR-006).
struct FileFacts {
    bool parsed = false;
    double seconds = 0.0;      // end tick under the merged tempo map (500,000 us per quarter before the first tempo)
    int pitchedTracks = 0;     // pitched parts: (chunk, channel) pairs with a note on a channel other than index 9
    bool drumTrack = false;    // a chunk with a note on channel index 9
    double share44 = 0.0;      // share of [0, end tick) under a 4/4 signature (none = 4/4)
};
FileFacts fileFacts(const std::vector<std::uint8_t>& bytes);

// The first failing validity check in the fixed order, or "" when the file passes (missing files are the caller's).
std::string validityReason(const FileFacts& f);

// Artist key: surrounding ASCII whitespace stripped, then casefolded (ASCII, Latin-1 Supplement, Latin Extended-A,
// Greek and Cyrillic uppercase, simple one-to-one folding). `limited` is set when the name holds a character whose
// case this rule does not fold (see research.md R6) or bytes that are not UTF-8.
std::string artistKey(std::string_view name, bool& limited);
// sha256("lakh:" + key) read as a big-endian number, mod 5.
int artistFold(std::string_view key);
// `\` as `\\`, tab as `\t`, CR as `\r`, LF as `\n` (TSV cells).
std::string escapeCell(std::string_view s);

// Inputs already read into memory (the command reads the files).
struct BestMatch {
    double score = 0.0;
    std::string track;
};
// match_scores.json -> best track per md5 (ties: the smaller track id). Error text on a malformed document.
bool bestTracks(const mg::Json& scores, std::map<std::string, BestMatch>& out, std::string& error);
// sid_mismatches.txt -> the track ids of `ERROR: <SONG TRACK> ...` lines; `unparsed` counts other non-empty lines.
std::set<std::string> mismatchTracks(std::string_view text, std::size_t& unparsed);
// lmd_full.tar.gz.sha256 -> {relative path: lowercase sha256} from `<hex> *<path>` lines.
std::map<std::string, std::string> sha256List(std::string_view text);

// The steps of FR-003 up to and including the artist step. `kept` is md5 -> (track, score) after one-per-track;
// counts go into `summary` (steps, removed, score_bins, mismatch numbers).
struct Kept {
    std::string track;
    double score = 0.0;
};
std::map<std::string, Kept> selectByMatch(const std::map<std::string, BestMatch>& best, const std::set<std::string>& mismatch,
                                          mg::JsonObject& summary);

// The counts-only summary of one MG-3703 table (FR-010). Error text on a header that is not the MG-3703 form or
// differing scorer_sha256 values.
bool stageSummary(std::string_view table, mg::JsonObject& out, std::string& error);

// The attribution text kept with every summary.
extern const char* const kAttribution;

}  // namespace mgevidence::lakh
