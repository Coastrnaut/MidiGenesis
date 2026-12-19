#pragma once
// MG-2039 (evaluation: harmony, system: measure): duration-aware chord fit. Each note is followed over its whole
// sounding span and judged against every chord sounding under it, as a time-weighted share. Time with no chord sounding
// is not judged and is reported as uncovered. The chord sounding at a tick and the chord-tone rule are the ones of the
// onset reading (melodyChordFitByTrack, metric_registry.h): the last chord by stable start with start <= t < start +
// duration; tones are the chord's pitch classes plus (root + tension) mod 12 for each planned tension. With no note
// crossing a chord change the span share equals the onset share. Descriptive only: no pass line until research
// calibrates one; the onset reading and its 0.5 line (frozen E29) are unchanged. Contract:
// specs/2039-mg-2039-evaluation-harmony-system-measure-part-1-of-2-part-2/contracts/span-chord-fit.md. Qt-free.
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

struct SpanChordFit {
    std::string track;
    std::string role;
    std::size_t notes = 0;
    std::int64_t coveredTicks = 0;    // sounding ticks while some chord sounds
    std::int64_t chordToneTicks = 0;  // covered ticks on a chord tone of the chord then sounding
    std::int64_t uncoveredTicks = 0;  // sounding ticks with no chord
    std::optional<double> share;      // chordToneTicks / coveredTicks; none when nothing is covered
};

// One entry per non-empty pitched track not on the percussion channel, in score order (as melodyChordFitByTrack).
std::vector<SpanChordFit> spanChordFitByTrack(const Composition& c, const HarmonicSettings& s);

}  // namespace mg::analysis
