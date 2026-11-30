#pragma once
// MG-234 bass interaction: six bass strategies with exact chord and pulse constraints (contrary motion against a lead,
// syncopated anticipations, two-note chromatic approach walking, delayed root, pedal-to-walking transition, call and
// response). Pure C++20, deterministic; no Qt. Context chords and other tracks are only read.
//
// Provenance: general bass-playing concepts (anticipation, chromatic approach, pedal point, call and response); all
// lines come from original rules; no transcribed bass line or artist style is used or imitated.
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::bassint {

inline constexpr int kMinBars = 2;
inline constexpr int kMinSpan = 15;  // high - low, so every pitch class fits inside [low + 2, high - 2]

// Reference lead used by bi_contrary_to_lead: one chord tone per beat in 67..84 (spec FR-003).
std::vector<Note> guideLead(const StrategyInput& in);

// Bass in contrary motion to any lead (sorted, non-overlapping notes): one chord tone at each lead onset in the span.
Result<std::vector<Note>> contraryBass(const std::vector<Note>& lead, const StrategyInput& in, RandomStream& rng);

// The notes strategy `id` renders from the same stream the registered strategy receives.
Result<std::vector<Note>> bassInteraction(const std::string& id, const StrategyInput& in, RandomStream& rng);

// Appends the six MG-234 strategies (bi_*). Called at the end of registerBuiltinStrategies.
void registerBassInteractionStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::bassint
