#pragma once
// MG-235 accompaniment textures: six keyboard textures built by rules over the current chord (stride, ragtime-style
// alternating bass, waltz, ostinato development, broken chords in contrary motion, sparse comping response). Pure
// C++20, deterministic; no Qt. Context chords and other tracks are only read.
//
// Provenance: generic keyboard-accompaniment idioms; no piece, transcription, recording or performer is used as a
// model, no note/rhythm/voicing table from any repertoire is stored, and no stylistic authenticity is claimed.
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::accomp {

inline constexpr int kMinBars = 2;
inline constexpr int kMinSpan = 24;  // high - low, so both register zones hold every pitch class

// The notes strategy `id` renders from the same stream the registered strategy receives.
Result<std::vector<Note>> accompanimentTexture(const std::string& id, const StrategyInput& in, RandomStream& rng);

// Appends the six MG-235 strategies (at_*). Called at the end of registerBuiltinStrategies.
void registerAccompanimentTextureStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::accomp
