#pragma once
// MG-233 percussion composition: six phrase-level drum strategies (call and response, orchestrated tom fills,
// brush-inspired accents, breakbeat variation, ostinato development, phrase-boundary fills) on a step grid using an
// exposed General MIDI percussion kit map. Output is meant for a Drums-role track (MIDI channel 10, index 9).
// Pure C++20, deterministic; no Qt.
//
// GM keys: the widely published GM1 percussion assignments already used by this repository's `gm::` constants. They
// were not verified against the official GM1 document (register source S086 limitation); no such claim is made.
// Provenance: general drumming concepts; all patterns are original rules; no sampled break, commercial pattern or
// recording is used or imitated.
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::perc {

inline constexpr int kMinBars = 2;
inline constexpr int kLowestKey = 35;   // the register must contain GM percussion keys 35..81
inline constexpr int kHighestKey = 81;

struct KitEntry {
    std::string name;
    int key = 0;        // GM percussion key
    int tomHeight = 0;  // 0 for non-toms; 1 (low floor tom) .. 6 (high tom)
};
const std::vector<KitEntry>& kitMap();  // 17 entries

// The hits strategy `id` renders (notes, duration half a step), from the same stream the strategy receives.
Result<std::vector<Note>> percussionHits(const std::string& id, const StrategyInput& in, RandomStream& rng);

// Appends the six MG-233 strategies (pc_*). Called at the end of registerBuiltinStrategies.
void registerPercussionCompositionStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::perc
