#pragma once
// MG-247 instrument idioms: five seeded, bounded strategies whose practical playing constraints (hand span and order,
// divisi spacing, guitar fingering, breath rests, call/response rhythm and register) are checkable from the notes, with
// stated exceptions. Instrument values are simplified general-practice defaults (sounding pitches): piano 21-108,
// violin section 55-103, guitar in standard tuning E2 A2 D3 G3 B3 E4 with frets 0-12 (40-76). Original
// implementation. Pure C++20, no Qt. See specs/247-mg-247-instrument-idioms.
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::ii {

inline constexpr int kMinSpan = 12;      // effective register high - low
inline constexpr int kMaxSteps = 8192;   // half-beat steps per run
inline constexpr int kMaxFret = 12;
inline constexpr int kFretSpan = 3;      // fretted notes within frets f .. f + 3
inline constexpr int kGuitarOpen[6] = {40, 45, 50, 55, 59, 64};

struct Range { int low; int high; };
// Documented range of strategy `id` (piano 21-108, divisi 55-103, guitar 40-76; others 0-127).
Range instrumentRange(const std::string& id);
// True when the pitches can be played as one guitar chord: distinct pitches on strictly increasing strings in pitch
// order, frets 0..12, fretted (non-zero) frets spanning at most 3; open strings are free.
bool fingerable(std::vector<int> pitches);
// Every shape of three to six of `tones` one hand can hold (see fingerable), each ascending, the list in ascending order.
std::vector<std::vector<int>> guitarShapes(const std::vector<int>& tones);

// The notes strategy `id` renders from the stream the registered strategy receives (sorted by start, then pitch).
// Errors: idiom.infeasible, idiom.budget, idiom.unknown_strategy.
Result<std::vector<Note>> instrumentIdiomStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng);

// Appends the five MG-247 strategies (ii_*). Called at the end of registerBuiltinStrategies.
void registerInstrumentIdiomStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::ii
