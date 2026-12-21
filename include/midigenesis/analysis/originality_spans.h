#pragma once
// MG-3806: matched spans for the originality screen (originality_screen.h). Three measurements over all pitched tracks:
//   spans    - passages the song shares with a reference, found over all tracks combined, with changed notes allowed and
//              the place in both songs; only a passage of the stated minimum counts as a hit;
//   reuse    - passages of the song that come back later in it, reported apart and never a hit;
//   baseline - the piano-roll cosine similarity of the song and each reference, for comparison only.
// Read-only, deterministic, offline, Qt-free. Contract:
// specs/3806-mg-3806-originality-screen-all-voices-and-spans/contracts/combined-screen.md.
#include <cstddef>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kSpanVersion = "mg-3806/1";
// The minimum span: notes that are equal in both songs, quarter-note beats in the reference, different pitches.
inline constexpr int kSpanMinNotes = 8;
inline constexpr int kSpanMinBeats = 8;
inline constexpr int kSpanMinPitches = 3;
// The tolerance: changed notes in a row, and one changed note in every kSpanChangedDivisor notes (a quarter).
inline constexpr int kSpanMaxChangedInARow = 2;
inline constexpr int kSpanChangedDivisor = 4;
inline constexpr int kSpanSeedNotes = 4;  // every passage holds one run of this many equal notes
inline constexpr std::size_t kSpanMaxPairTracks = 16;  // the tracks whose pairs are merged
inline constexpr std::size_t kSpanMaxEntries = 64;

struct SpanReference {
    std::string label;
    const Composition* song = nullptr;
};

struct SpanReport {
    Json spans;  // version, lines, minimum, tolerance, entries, dropped, short_matches, longest_short
    Json reuse;  // note, entries, dropped
    std::set<std::pair<std::size_t, std::string>> hits;  // (reference index, song track name) of every span found
    bool hit() const { return !hits.empty(); }
};

SpanReport findSpans(const Composition& song, const std::vector<SpanReference>& references);

// name, version, rule, status (computed | absent), reason when absent, entries.
Json pianoRollBaseline(const Composition& song, const std::vector<SpanReference>& references);

}  // namespace mg::analysis
