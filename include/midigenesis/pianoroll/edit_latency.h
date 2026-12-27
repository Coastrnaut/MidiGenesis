#pragma once
// MG-2500 (extends MG-430): edit latency of the active track on a huge score. One note of the active track is edited at
// a time (its pitch +1, 127 folded to 0; notes in song order) and the scene is rebuilt with Scene::rebuild(edited,
// previous), which takes over every untouched track; the full rebuild (Scene::build) is timed for comparison. Steady
// clock, nearest-rank statistics. Qt-free, offline. Contract:
// specs/2500-mg-2500-extends-mg-430-large-score-indexing/contracts/bench-active-track-edit.md.
#include <cstddef>
#include <string>

#include "midigenesis/core/score.h"

namespace mg::roll {

struct EditTimingStats {
    double medianMs = 0.0;
    double p95Ms = 0.0;
    double maxMs = 0.0;
};

struct ActiveTrackEditTiming {
    std::size_t notes = 0;         // notes of the song
    std::string activeTrack;       // its name
    int warmups = 0, edits = 0;    // the active-track rebuilds (warm-ups are not timed into the statistics)
    EditTimingStats active;
    int fullWarmups = 0, fullEdits = 0;
    EditTimingStats full;
    std::size_t reusedMin = 0, reusedMax = 0;  // tracks taken over by each timed active-track rebuild
    std::size_t fullReusedMax = 0;             // by the full rebuilds (0: build() takes over nothing)
    std::size_t tracks = 0;
    std::string error;  // "" or the scene error code (roll.edit_latency.no_track: no such track or no notes in it)
};

ActiveTrackEditTiming activeTrackEditTiming(const Composition& song, StableId activeTrack, int warmup, int iterations,
                                            int fullWarmup, int fullIterations);

}  // namespace mg::roll
