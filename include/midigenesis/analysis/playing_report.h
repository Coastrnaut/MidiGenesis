#pragma once
// MG-3056: how long each part sounds, how long its notes are only shortened and how long it really rests.
// Contract: specs/3056-mg-3056-cap-evaluation-metrics-rhythm-metric-eng/contracts/playing-report.md.
// Numbers only; no judgement. Part of mg_core: no Qt, no I/O.
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

// The length of a note divided by the distance to the next start: 1 = tied to it, above 1 = overlapping.
struct PlayingGate {
    double lowest = 0, middle = 0, highest = 0;
};

struct PlayingTrack {
    std::string track, role;
    int notes = 0;
    // Shares of the time, together 1.
    double sounding = 0, pedalHeld = 0, shortened = 0, rest = 0;
    int rests = 0, shortenedNotes = 0;
    double longestRestBeats = 0;
    // MG-2999: pedal, gate and overlap (specs/2999-mg-2999-cap-evaluation-metrics-articulation-metric-eng/contracts/).
    int pedalPresses = 0;
    double pedalShare = 0;           // of the time
    std::optional<PlayingGate> gate;  // none without a next note
    int shortGates = 0;              // notes that sound for less than half their place
    int overlaps = 0;                // notes that still sound when a later one starts
    int samePitchOverlaps = 0;       // of these: the same pitch is struck again
    // MG-3378: the time at least one note sounds by its written length, and the pedal-sustained time (from the end
    // of a note while the pedal, already down then, still holds it; a pedal that holds nothing counts 0, so it can be less
    // than the pedal_held time above), in beats and seconds, reported apart, never summed. All >= 0.
    double noteBeats = 0, noteSeconds = 0, pedalSustainedBeats = 0, pedalSustainedSeconds = 0;
};

struct PlayingReport {
    std::vector<PlayingTrack> tracks;  // pitched tracks in score order
    std::vector<std::string> leftOut;  // drum tracks: the length of a hit means nothing
    // MG-3378: the arrangement length of the scope (to the song end: the later of the last note end and the last
    // section end), in beats and seconds. >= 0.
    double arrangementBeats = 0, arrangementSeconds = 0;
    bool empty() const { return tracks.empty() && leftOut.empty(); }
};

struct PlayingScope {
    int track = -1;            // index in the score; -1 = every track
    Tick from = 0, to = -1;    // to < 0 = the end of the song
};

PlayingReport playingReport(const Composition& song, const PlayingScope& scope = {});
Json playingReportToJson(const PlayingReport& report);  // with the bounds that the rule uses
// One sentence for each track, then what was left out and the rule.
std::string playingReportText(const PlayingReport& report);

// MG-3378: beats between two ticks, each bar counted in its own beat (the metre's denominator note).
double beatsBetween(const Composition& song, Tick from, Tick to);
// MG-3378: how long the track's sustain pedal (controller 64 from value 64) still holds from `at`, in beats, at most to
// the song end; 0 when the pedal is up at `at`.
double pedalSustainedBeatsFrom(const Composition& song, const Track& track, Tick at);

}  // namespace mg::analysis
