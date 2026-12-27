#pragma once
// MG-2288 (extends MG-037): how typical each motif of a song is under two order-1 interval models, the baseline (the
// original exercises the markov_order1/2 strategies train on) and the song's own melody line with that motif's notes
// left out. Read-only, deterministic, offline, Qt-free; nothing is generated. Contract:
// specs/2288-mg-2288-extends-mg-037-markov-melody/contracts/analyze-markov-compare.md.
//
// The melody line is analysis::melodyNotes (MG-617), or the given track's notes in time order (highest pitch when notes
// start together). A motif's pitches are its first occurrence in the song: the first track in score order holding a note
// with its id, from that note on while the notes (time order, highest pitch on equal starts) keep the id; without such a
// note, its scale degrees from the song key's tonic. The project model is trained (order 1, provenance original) on the
// melody line without every note carrying the motif id, split into runs at each left-out note. Scores: see
// generators::markovIntervalScore; the vocabulary is the intervals either model knows plus the motif's own. closer_to is
// "tie" when the means differ by less than kMarkovTieBits.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr double kMarkovTieBits = 0.05;

struct MarkovSideScore {
    double meanLog2 = 0.0;
    double seenShare = 0.0;
};

struct MarkovMotifRow {
    std::string id;                          // motif id, or "melody" when the song has no motif
    std::string source;                      // notes | degrees | melody
    std::vector<int> intervals;
    std::string reason;                      // "" or no_intervals
    std::optional<MarkovSideScore> baseline;
    std::optional<MarkovSideScore> project;
    std::string projectReason;               // "" | no_motif | project_too_short
    std::string closerTo;                    // baseline | project | tie | "" when either side is missing
};

struct MarkovMotifComparison {
    int order = 1;
    std::size_t baselineSequences = 0;
    std::size_t baselineIntervals = 0;
    std::vector<MarkovMotifRow> rows;  // plan motif order
};

// `melodyTrack` null = the MG-617 melody line.
MarkovMotifComparison markovMotifComparison(const Composition& c, const Track* melodyTrack = nullptr);
Json toJson(const MarkovMotifComparison& m);

}  // namespace mg::analysis
