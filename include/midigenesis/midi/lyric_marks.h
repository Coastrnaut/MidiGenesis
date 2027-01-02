// MG-4123: fitted words of a part, kept in the song's stored settings and written as MIDI lyric events. Qt-free.
//   key   "lyric.track.<part id>" (the track's stable id, decimal)
//   value JSON text, at most 64 KiB: {"words": TEXT, "events": [[tick, "syllable"], ...]}
//         "words" 1..4,096 bytes (the words as typed); event text 1..64 bytes; ticks ascending, never negative
// An entry that does not parse gives nothing (no event, no error). A song without entries exports as before.
#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/midi/smf.h"

namespace mg::midi {

inline constexpr std::size_t kMaxLyricEntryBytes = 64 * 1024;
inline constexpr std::size_t kMaxLyricWordsBytes = 4096;
inline constexpr std::size_t kMaxLyricEventBytes = 64;
// The key of every entry starts with this; the part id follows.
inline constexpr const char* kLyricEntryPrefix = "lyric.track.";

struct LyricEntry {
    std::string words;
    std::vector<std::pair<Tick, std::string>> events;  // ascending ticks
    bool operator==(const LyricEntry&) const = default;
};

// "lyric.track.<id>".
std::string lyricEntryKey(StableId trackId);

// The stored JSON text, or nothing when the entry breaks a bound above.
std::optional<std::string> encodeLyricEntry(const LyricEntry& e);

// The entry, or nothing when the text is not a valid entry.
std::optional<LyricEntry> decodeLyricEntry(const std::string& text);

// The entry of `track` in `c`, when it has a valid one.
std::optional<LyricEntry> lyricEntryOf(const Composition& c, StableId trackId);

// Appends one lyric meta event (FF 05) per entry event to `out`, only at ticks where `track` has a note starting (a
// zero-length note does not count): an event whose tick no longer starts a note is left out, never moved, and added to
// `leftOut` when that is given (the events written are the same with or without it). Returns the number written.
std::size_t appendLyricEvents(const Track& track, const LyricEntry& entry, RawTrack& out,
                              std::vector<std::pair<Tick, std::string>>* leftOut = nullptr);

// The fitted words of `c` for a message, by part: `Lead: "'ev-ery 'night"; bass: "'la"` (a part without a name has its
// role's name; words of a part that is gone come last as "a removed part"). Each text is cut to about 60 bytes at a
// character, line breaks become spaces, and at most four parts are quoted, then "N more parts". Empty without words.
std::string fittedWordsText(const Composition& c);

// The sentence for a person after a compile that dropped `words` (a fittedWordsText); empty when `words` is empty.
// MG-4820: `keeper` is what still has them; empty when nothing does.
std::string droppedWordsText(const std::string& words, const std::string& keeper = "the version before this one");

}  // namespace mg::midi
