#pragma once
// MG-523 external MIDI output schedule (Qt-free). Turns a composition into time-ordered packed MIDI 1.0 short
// messages for an external device: each audible track's program change at time 0 (mute/solo respected, as the
// renderer does), its control events and its notes, on the track's channel. At equal times note-offs precede
// note-ons so a repeated pitch is re-struck. safeResetMessages is the safe stop (S151, S604): explicit note-offs
// for the notes known to be sounding, then on all 16 channels sustain off (CC 64 = 0), All Sound Off (CC 120),
// Reset All Controllers (CC 121) and All Notes Off (CC 123).
#include <cstdint>
#include <utility>
#include <vector>

#include "midigenesis/core/project.h"

namespace mg::midi::output {

struct TimedMessage {
    double seconds = 0.0;
    std::uint32_t packed = 0;
    bool operator==(const TimedMessage&) const = default;
};

std::vector<TimedMessage> scheduleComposition(const Composition& c, double fromSeconds = 0.0);

// sounding: (channel 0..15, pitch 0..127) pairs.
std::vector<std::uint32_t> safeResetMessages(const std::vector<std::pair<int, int>>& sounding);

inline constexpr int kResetControllersPerChannel = 4;  // CC 64, 120, 121, 123

}  // namespace mg::midi::output
