#pragma once
// MG-228 tonal motion: six strategies that plan explicit key segments, one chord per bar and cadence boundaries
// (pivot, common-tone, direct and sequential modulation, tonicization, return to the tonic), rendered with the
// MG-227 renderer. Pure C++20, deterministic; no Qt.
//
// Provenance: modulation types, tonicization and closely related keys from common-practice pedagogy (e.g.
// Aldwell & Schachter; Kostka & Payne; Piston), chromatic mediants (Kopp 2002) and tonal plans (Caplin 1998).
// Structures and choices are original; no piece is reproduced.
#include <cstddef>
#include <string>
#include <vector>

#include "midigenesis/generators/harmonic_progressions.h"

namespace mg::gen::tonal {

struct KeySegment {
    Tick start = 0;
    Tick end = 0;
    int tonic = 0;       // pitch class
    bool minor = false;  // natural minor when true
    std::string kind;    // "key" or "tonicization" (a region inside a key segment)
};
struct CadenceBoundary {
    Tick at = 0;            // onset of the segment's final tonic
    std::size_t segment = 0;  // index into TonalPlan::segments (key segments only)
};
struct TonalPlan {
    std::vector<KeySegment> segments;          // time order; tonicization regions follow their key segment
    std::vector<prog::HarmonySpan> chords;     // one per bar
    std::vector<CadenceBoundary> cadences;     // one per key segment
};

// The plan strategy `id` renders; `in.params` must hold every parameter and `rng` must be the strategy's stream.
// Context chords are not used and never modified.
Result<TonalPlan> tonalPlan(const std::string& id, const StrategyInput& in, RandomStream& rng);

// Appends the six MG-228 strategies (tm_*). Called at the end of registerBuiltinStrategies.
void registerTonalMotionStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::tonal
