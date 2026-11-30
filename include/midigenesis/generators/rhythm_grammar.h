#pragma once
// MG-231 rhythm grammar: seven strategies (additive grouping, metric displacement, complementary rhythm, hocket,
// hemiola, cross-rhythm, alternating density) built on an exact pulse grid of half a beat, with two register
// layers and three accent levels. Parameter `variant`: 0 = seeded, 1 and 2 = fixed variants with exact fixtures.
// Pure C++20, deterministic; no Qt.
//
// Provenance: additive rhythm, metric displacement, hemiola, cross-rhythm, hocket and complementary layers as general
// music-theory concepts; metrical hierarchy (Longuet-Higgins & Lee 1984, S019) and pulse-grid rotation (Toussaint
// 2005, S021). Patterns and fixed variants are original; no named groove template or recording is used.
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::rgram {

inline constexpr int kMinRegister = 24;  // semitones: two register halves of an octave each
inline constexpr int kMinBars = 2;
inline constexpr int kRedraws = 16;      // bounded redraws of seeded choices before the variant-1 fallback
inline constexpr int kVelocity[3] = {68, 92, 112};  // accent none / medium / strong

struct RhythmEvent {
    Tick start = 0;
    Tick duration = 0;  // > 0
    int layer = 0;      // 0: lower register half, 1: upper register half
    int accent = 0;     // 0 none, 1 medium, 2 strong
    bool operator==(const RhythmEvent&) const = default;
};
struct RhythmFigure {
    Tick pulse = 0;                   // half a beat of the active metre
    std::vector<RhythmEvent> events;  // sorted by (start, layer)
};

// The figure strategy `id` renders, from the same stream the strategy receives; `in.params["variant"]` (default 0).
Result<RhythmFigure> rhythmFigure(const std::string& id, const StrategyInput& in, RandomStream& rng);

// Appends the seven MG-231 strategies (rg_*). Called at the end of registerBuiltinStrategies.
void registerRhythmGrammarStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::rgram
