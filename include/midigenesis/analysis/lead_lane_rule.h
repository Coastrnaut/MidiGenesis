#pragma once
// MG-3704 (shared with MG-3706): the declared MIDI lead-lane rule `mg3706-highest-median-30pct-v1`
// (specs/3704-mg-3704-lakh-metric-scoring, FR-017). The lead lane of a song is its pitched track with the highest median
// pitch among those that sound in at least 30% of the song's bars; ties go to the lower track index; no qualifying track
// means no lead lane.
//  - Pitched track: a track with at least one note whose role is neither Drums nor Percussion (the tracks
//    `analyze --melody-track` accepts).
//  - Bars: bar 0 up to the bar holding the last tick sounded by any note of the song (all tracks), under the song's
//    time map; a note sounds in every bar that [start, start + duration) touches (a zero-length note in its start bar).
//  - Median pitch: the median of the track's note pitches, one value per note; for an even count the mean of the two
//    middle values.
// Track indices are positions in Composition::tracks. Qt-free, deterministic, reads nothing.
#include <cstddef>
#include <optional>

#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kLeadLaneRuleName = "mg3706-highest-median-30pct-v1";
inline constexpr double kLeadLaneMinBarCoverage = 0.30;

struct LeadLaneChoice {
    std::optional<std::size_t> track;     // index into Composition::tracks; nullopt = no lead lane
    std::optional<double> medianPitch;    // the chosen track's median MIDI pitch
};

LeadLaneChoice leadLaneByRule(const Composition& song);

// The median pitch and bar coverage (0..1) of one track under the rule's definitions (coverage 0 for an empty song).
double trackMedianPitch(const Track& track);
double trackBarCoverage(const Composition& song, const Track& track);

}  // namespace mg::analysis
