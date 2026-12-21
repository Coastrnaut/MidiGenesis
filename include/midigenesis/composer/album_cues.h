#pragma once
// MG-2204: the album cue sheet (order, start time, length and gap of every song) and the transition preview (the end of
// one song, a gap, the start of the next as one song). Contract: specs/2204-mg-2204-rs-001-residual-no-cue-sheet-or-
// transition-preview-in-src-gi/contracts/studio-album-cues.md. Part of mg_core: no Qt, no network, no file I/O.
//   Song length = the latest note end through the song's tempo map, rounded to the millisecond (0 without notes).
//   Start of song k = sum of the rounded lengths and gaps of the songs before it, so the written numbers add up.
//   The transition is placed by time in seconds on a new tempo map (480 ppq) that carries each part's tempo changes.
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/composer/album.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::album {

inline constexpr const char* kCueSheetSchema = "mg.album.cue_sheet/1";
inline constexpr const char* kTransitionSchema = "mg.album.transition/1";
inline constexpr std::int64_t kDefaultGapMs = 2000;
inline constexpr std::int64_t kDefaultWindowMs = 15000;
inline constexpr std::int64_t kMaxCueMs = 600000;  // 600 s: the largest gap, tail or head
inline constexpr int kTransitionPpq = 480;

// "S", "S.s", "S.ss" or "S.sss" (ASCII digits, at most 3 decimals) -> milliseconds; nullopt otherwise (no sign, no
// exponent, no locale).
std::optional<std::int64_t> parseSecondsMs(std::string_view text);
// Milliseconds as "H:MM:SS.mmm".
std::string clockText(std::int64_t ms);
// The latest note end of the song through its tempo map, rounded to the millisecond; 0 without notes.
std::int64_t songLengthMs(const Composition& c);

struct CueOptions {
    std::int64_t gapMs = kDefaultGapMs;        // album-wide gap (rule "album")
    std::optional<std::vector<std::int64_t>> gapsMs;  // one per transition (rule "list"); wins over gapMs when set
};
struct CueRow {
    int position = 0;  // 1-based
    std::string id, title, songRevision;
    std::int64_t startMs = 0, lengthMs = 0, gapMs = 0;
};
struct CueSheet {
    std::string gapRule = "album";  // album | list
    std::vector<CueRow> rows;
    std::int64_t totalMs = 0;
};
// `scores` and `revisions` are parallel to a.tracks (nullptr / "" for a track without a song version). Errors:
// studio.usage.gap (a value out of 0..600 s, or a list whose length is not tracks - 1), ws.album.cue_track (a track
// without a song version; the message names it).
Result<CueSheet> cueSheet(const Album& a, const std::vector<const Composition*>& scores, const std::vector<std::string>& revisions,
                          const CueOptions& opt);
Json cueSheetJson(const CueSheet& s);    // the "rows", "gap_rule", "total_seconds", "length_rule" members
std::string cueSheetCsv(const CueSheet& s);  // header + one row per song; RFC 4180 quoting; LF line ends

struct TransitionOptions {
    std::int64_t tailMs = kDefaultWindowMs;
    std::int64_t headMs = kDefaultWindowMs;
    std::int64_t gapMs = kDefaultGapMs;
    std::string fromLabel = "1", toLabel = "2";  // prefixes of the track names ("1: Bass")
};
struct TransitionChannel {
    std::string track;
    int channel = 0, program = 0;
    bool programResent = false;  // the part's program is sent again where it starts
};
struct TransitionPart {
    std::int64_t fromMs = 0, toMs = 0;  // the window, in the song's own time
    double startBpm = 120.0;            // tempo in force at the window start
    std::size_t notes = 0;              // notes in the preview
};
struct TransitionPreview {
    Composition song;
    TransitionPart from, to;
    std::int64_t secondStartsMs = 0;  // where the second part starts in the preview
    std::vector<TransitionChannel> channels;
};
// Errors: studio.usage.window (tail or head not in (0, 600] s), studio.usage.gap (gap not in [0, 600] s).
Result<TransitionPreview> transitionPreview(const Composition& a, const Composition& b, const TransitionOptions& opt);
// The report members (without "from"/"to" song identities, which the caller adds): windows, gap, second part start,
// tempos, note counts, channels.
Json transitionJson(const TransitionPreview& p, std::int64_t gapMs);

}  // namespace mg::album
