#pragma once
// MG-3551: the names of a song as they are written into a request. Names, keys and chord names can come from files of
// other people, so each one is a single plain line of limited length. A plain name is sent as it is. Part of mg_core.
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/score.h"

namespace mg::ai {

inline constexpr std::size_t kMaxSentTrackNameBytes = 64;  // an answer may name a track with at most 64 bytes
inline constexpr std::size_t kMaxPlainValueBytes = 64;

// A key, roman numeral or chord name: one line, at most kMaxPlainValueBytes.
std::string plainValue(std::string_view value);

// The name a request uses for each track, and the way back from an answer.
// "Lead" stays "Lead"; a name that has to be cleaned or cut gets the track's id: "Lead - Organ #3"; an empty one "track #3".
class SentTrackNames {
public:
    explicit SentTrackNames(const Composition& song);
    const std::string& at(std::size_t track) const { return sent_.at(track); }
    // The places of the tracks that `name` means: the tracks with that name in the song, else the one it was sent for.
    std::vector<std::size_t> tracksNamed(std::string_view name) const;
    // The sent names of the tracks with this name in the song, each once.
    std::vector<std::string> sentFor(std::string_view songName) const;
    // The name in the song when `name` means exactly one track and that track's name is its own; else `name`.
    std::string songName(std::string_view name) const;

private:
    std::vector<std::string> song_, sent_;
};

// A copy of the song for reading into a request: track names as above, every other name, key, roman numeral and chord name
// plain. Notes, ids, places and locks are the same. A song with plain names gives an equal copy.
Composition songForProvider(const Composition& song);
// True when songForProvider would change nothing.
bool hasPlainNames(const Composition& song);

}  // namespace mg::ai
