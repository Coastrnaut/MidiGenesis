#pragma once
// MG-1986 (album, system: measure, part 2): transition detectors at section boundaries. The rules are the transition
// design doc, specs/1986-mg-1986-album-system-measure-part-2/contracts/transition-detectors.md:
//  - thinning: the last bar before the boundary has fewer sounding tracks or fewer onsets than the bar before it;
//  - sweep: a pitched track's top line has a run of at least 3 onsets in one direction lasting at least one beat;
//  - ramp: over the bar's beats that hold onsets (at least 3), the mean velocity or the onset count never falls and
//    ends higher than it starts.
// A detection confirms the device is present; it is not a quality judgement. Qt-free, offline, deterministic.
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kTransitionsSchema = "mg.transitions/1";
inline constexpr const char* kAlbumTransitionsSchema = "mg.album_transitions/1";
inline constexpr const char* kTransitionsNote = "A detection confirms the device is present; it is not a quality judgement.";
inline constexpr int kSweepMinNotes = 3;
inline constexpr int kRampMinBeats = 3;

struct TransitionDevice {
    std::string device;  // thinning | sweep | ramp
    bool evaluated = true;
    bool present = false;
    std::string reason;  // "" | no_window_before
    // thinning
    int tracksBefore = 0, tracksWindow = 0, onsetsBefore = 0, onsetsWindow = 0;
    // sweep
    std::string track, direction;  // direction up | down
    int notes = 0;
    double beats = 0.0;
    // ramp
    std::string kind;            // velocity | density
    std::vector<double> values;  // per beat with onsets
};

struct BoundaryTransitions {
    int index = 0;
    int windowBars = 1;  // MG-1549: bars inspected before the boundary (reported as window_bars when not 1)
    int bar = 1;  // 1-based start bar of the section after the boundary
    std::string from, to;
    std::vector<TransitionDevice> devices;  // thinning, sweep, ramp
};

struct TransitionReport {
    std::vector<BoundaryTransitions> boundaries;
};

struct AlbumSongTransitions {
    std::string trackId;
    TransitionReport report;
};

struct AlbumTransitionReport {
    std::vector<AlbumSongTransitions> tracks;
};

// MG-1549 (CAP-0185 AC-3): the window is the N bars before each boundary (cut at bar 1); thinning compares it with
// the N bars before it (not evaluated when nothing is before it); sweep and ramp look across the whole window.
inline constexpr int kTransitionWindowMaxBars = 8;
struct TransitionOptions {
    int windowBars = 1;  // 1..kTransitionWindowMaxBars
};
// Error: transitions.bad_window (window outside 1..8). transitions(c) is transitionsWith(c, {}).
Result<TransitionReport> transitionsWith(const Composition& c, const TransitionOptions& options);
TransitionReport transitions(const Composition& c);
// Songs in album order (track id, song).
AlbumTransitionReport albumTransitions(const std::vector<std::pair<std::string, Composition>>& songs);
Json transitionsJson(const TransitionReport& r);
Json albumTransitionsJson(const AlbumTransitionReport& r);

}  // namespace mg::analysis
