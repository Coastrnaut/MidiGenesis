#pragma once
// MG-3708: descriptive human-performance statistics of one drum window (research-datasets.md "Groove addendum",
// sha256 8e341126...). They describe human drumming only: never a registered metric, a score term, a gate or a target
// (decisions 233, 242 and 243). Qt-free; pure functions of the window extract (drum part, General MIDI pitches).
#include <cstddef>
#include <optional>
#include <vector>

#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kDrumDescriptivesLabel = "human performance; the charts are quantised by design; not a target";

enum class DrumGroup { Kick, Snare, Hat };
// Kick 35, 36; snare 38, 40; hat 42, 44, 46; nullopt for every other pitch.
std::optional<DrumGroup> drumGroupOf(int pitch);
const char* drumGroupName(DrumGroup g);  // "kick", "snare", "hat"

struct OnsetOffset {
    DrumGroup group = DrumGroup::Kick;
    int position = 0;      // 16th slot 0..15 of a 4/4 bar
    double offsetMs = 0;   // onset minus the nearest 16th grid point, in ms (positive = late)
};

struct WindowDescriptives {
    std::optional<double> ghostShare;    // snare hits with velocity < 0.5 x the window's median snare velocity; null without snare
    std::optional<double> velocityGap;   // median non-ghost minus median ghost snare velocity; null without ghosts or non-ghosts
    std::optional<double> hatIqr;        // IQR (type 7) of hat velocities; null with fewer than 2 hat hits
    std::vector<OnsetOffset> offsets;    // kick, snare and hat onsets in 4/4 bars, in note order
    std::size_t non44Onsets = 0;         // kick, snare and hat onsets in bars that are not 4/4 (skipped)
};

// The window's statistics over every note of every track of `window` (the part-mode extract).
WindowDescriptives describeDrumWindow(const Composition& window);

}  // namespace mg::analysis
