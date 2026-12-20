#pragma once
// MG-1573 (CAP-0204 AC-1): the count-in before a recording. countInPlan builds what is played during the count-in (a
// playback-only composition: one percussion track on MIDI channel 10 with a wood-block click per beat, the first beat
// of each bar accented, and optionally a bass drum on beat 1 and closed hi-hats on every eighth note) and its length
// in milliseconds, from the tempo and meter at the record position. The plan is never written into the song, the take
// or an export. Part of mg_core: no Qt.
#include <cstdint>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/core/result.h"

namespace mg::midi::countin {

inline constexpr int kAccentPitch = 76;   // high wood block
inline constexpr int kClickPitch = 77;    // low wood block
inline constexpr int kKickPitch = 36;     // bass drum 1
inline constexpr int kHatPitch = 42;      // closed hi-hat
inline constexpr int kChannel = 9;        // MIDI channel 10 (zero-based 9)

struct CountInSettings {
    int bars = 0;        // 0..2; 0 = no count-in (the default: recording starts at once, as in MG-522)
    bool drums = false;  // add kick and hi-hats to the click
    bool operator==(const CountInSettings&) const = default;
};

struct CountInPlan {
    Composition click;           // playback only; notes from tick 0 at the record position's tempo and meter
    std::int64_t lengthMs = 0;   // time from the start of the count-in to the start of the take
    int bars = 0;
    int beats = 0;               // clicks in all
};

// Refusal record.count_in when bars is outside 0..2. bars 0: empty plan, lengthMs 0.
Result<CountInPlan> countInPlan(const Composition& song, Tick recordTick, const CountInSettings& settings);

// "Count-in: 1 bar" / "Count-in: 2 bars, with drums" / "No count-in".
std::string countInText(const CountInSettings& settings);

}  // namespace mg::midi::countin
