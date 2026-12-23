#pragma once
// Internal (not installed): the chord rules of the duration-aware chord fit (MG-2039), shared with the classes of
// non-chord tones (MG-3380). They are the rules of the onset reading. Defined in chord_fit_span.cpp.
#include <vector>

#include "midigenesis/core/score.h"

namespace mg::analysis::detail {

std::vector<const ChordEvent*> chordsByStart(const Composition& c);  // chords of equal start keep their order
// The chord sounding at t: the last one of `chords` (from chordsByStart) with start <= t < end; null when none sounds.
const ChordEvent* chordAtTick(const std::vector<const ChordEvent*>& chords, Tick t);
// A pitch class of the chord, or (root + tension) mod 12 of a planned tension.
bool isChordTone(const ChordEvent& ch, const std::vector<int>& tensions, int pitch);

}  // namespace mg::analysis::detail
