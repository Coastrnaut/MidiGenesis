#pragma once
// MG-2072 (AC-4): a small shift and another loudness for each drum, depending on its place in the bar and drawn from the seed.
// Contract: specs/2072-mg-2072-evaluation-rhythm-system-create-part-2/contracts/drum-feel.md. Off (0 percent) by default.
// The values are a convention, not measured. Part of mg_core: no Qt, no network.
#include <cstdint>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/core/time.h"

namespace mg::gen {

inline constexpr const char* kDrumFeelValuesLabel = "convention, not measured";

enum class DrumVoice { Kick, Snare, HiHat, Cymbal, Tom, Other };
enum class BarPlace { FirstBeat, Beat, HalfBeat, Between };
const char* drumVoiceName(DrumVoice v);  // kick, snare, hi-hat, cymbal, tom, other
// The General MIDI drum of a note; Other when the track is not on the drum channel, because its notes are pitches there.
DrumVoice drumVoiceOf(int pitch, bool generalMidi);
BarPlace barPlaceOf(Tick start, const TimeMap& timeMap);

// The largest shift at 100 percent: one fifth of a sixteenth note.
Tick drumFeelMaxShift(const TimeMap& timeMap);

// The same hits in the same order with their new starts and velocities. percent 0..100 (clamped); 0 returns the notes as they
// are. Pitch and number stay, every hit stays in its bar, and locked hits do not change. A hit that would touch the next hit of
// the same drum ends there.
std::vector<Note> applyDrumFeel(std::vector<Note> notes, const TimeMap& timeMap, bool generalMidi, int percent, std::uint64_t seed);

}  // namespace mg::gen
