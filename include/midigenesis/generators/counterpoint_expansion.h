#pragma once
// MG-229 counterpoint expansion: seven two-voice counterpoint strategies (second, third and fourth species,
// florid, invertible at the octave, strict contrary motion, rhythmic imitation) found by bounded, seeded
// depth-first search under style-dependent rules, playable ranges and voice-independence limits.
// Pure C++20, deterministic; no Qt.
//
// Provenance: species counterpoint (J. J. Fux, Gradus ad Parnassum, 1725, as summarised in modern texts such as
// Jeppesen, Counterpoint, and Salzer & Schachter, Counterpoint in Composition), invertible counterpoint at the
// octave and imitation from the same pedagogy. Rule thresholds, the search and the rhythm patterns are original;
// no exercise or melody is copied.
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::cpx {

inline constexpr int kMinRegister = 24;    // semitones: two voices of playable range
inline constexpr int kMaxAmbitus = 16;     // semitones per voice (a major tenth)
inline constexpr int kMaxVertical = 19;    // semitones between the voices (a compound fifth)
inline constexpr int kMaxSimilarRun = 3;   // consecutive similar-motion steps between downbeats
inline constexpr long kSearchBound = 300000;  // search nodes per line
inline constexpr int kAttempts = 16;          // fresh lower lines tried before failing

struct VoiceNote {
    Tick start = 0;
    Tick duration = 0;
    int pitch = 60;
    bool operator==(const VoiceNote&) const = default;
};
struct TwoVoices {
    std::vector<VoiceNote> lower;  // cantus firmus or leader
    std::vector<VoiceNote> upper;  // counterpoint or follower
};

// The two voices strategy `id` renders, from the same stream the strategy receives (the registry's substream).
Result<TwoVoices> counterpointVoices(const std::string& id, const StrategyInput& in, RandomStream& rng);

// Appends the seven MG-229 strategies (cpx_*). Called at the end of registerBuiltinStrategies.
void registerCounterpointExpansionStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::cpx
