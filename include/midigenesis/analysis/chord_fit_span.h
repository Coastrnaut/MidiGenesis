#pragma once
// MG-2039 (evaluation: harmony, system: measure): duration-aware chord fit. Each note is followed over its whole
// sounding span and judged against every chord sounding under it, as a time-weighted share. Time with no chord sounding
// is not judged and is reported as uncovered. The chord sounding at a tick and the chord-tone rule are the ones of the
// onset reading (melodyChordFitByTrack, metric_registry.h): the last chord by stable start with start <= t < start +
// duration; tones are the chord's pitch classes plus (root + tension) mod 12 for each planned tension. With no note
// crossing a chord change the span share equals the onset share. Descriptive only: no pass line until research
// calibrates one; the onset reading and its 0.5 line (frozen E29) are unchanged. Contract:
// specs/2039-mg-2039-evaluation-harmony-system-measure-part-1-of-2-part-2/contracts/span-chord-fit.md. Qt-free.
// MG-3375: the parts of each note one by one (which chord, chord tone or not) and the share by count beside the share by
// time. Contract: specs/3375-mg-3375-full-review-group-draft-10a/contracts/segments.md.
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/json.h"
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

// One part of one note between two cuts (the note's ends and every chord start or end inside it, so a chord written again
// cuts too). One chord, or none, sounds over the whole part.
struct ChordFitSegment {
    std::size_t note = 0;  // index in the track's stored notes
    int pitch = 0;
    Tick start = 0;
    Tick end = 0;                      // exclusive, always after start
    std::optional<std::size_t> chord;  // index in Composition::chords; none when no chord sounds
    bool chordTone = false;            // false when there is no chord: such a part is not judged
};

struct TrackSegments {
    std::string track;
    std::size_t trackIndex = 0;             // index in Composition::tracks
    std::vector<ChordFitSegment> segments;  // by note index, then start
    std::optional<double> countShare;       // chord-tone parts / parts under a chord; none when no part is under one
};

// The same tracks in the same order as spanChordFitByTrack, whose totals the parts add up to.
std::vector<TrackSegments> spanChordFitSegments(const Composition& c, const HarmonicSettings& s);

// Adds the segments to a report of adherenceInstrumentJson made from the same score: chord_fit.segments, and per track
// track_index and span_chord_tone_count. Without a chord map the list is empty and the count null. MG-3380: a part that is no
// chord tone also has class, reason, flag and resolves_to (non_chord_class.h), and each track non_chord and flagged.
void addChordFitSegments(Json& report, const Composition& score);
// The outcome and one line per track of a report that addChordFitSegments has filled.
std::string chordFitSegmentsText(const Json& report);

}  // namespace mg::analysis
