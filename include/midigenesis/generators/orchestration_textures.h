#pragma once
// MG-246 orchestration textures: six seeded, bounded strategies whose textural roles (layers, choirs, foreground and
// background) are encoded in the notes by register band, onset grid, duration and velocity, so every role can be read
// back from the notes. Bands split the register's scale ranks 0..P-1: band i of B = ranks floor(i P / B) ..
// floor((i + 1) P / B) - 1. General orchestration practice; original implementation. Pure C++20, no Qt.
// See specs/246-mg-246-orchestration-textures.
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::ot {

inline constexpr int kMinSpan = 12;        // high - low
inline constexpr int kMaxSteps = 8192;     // half-beat steps per run
inline constexpr int kSparseMinBars = 4;   // ot_sparse_to_dense sections

// Band arithmetic over P ranks and B bands.
int bandOf(int rank, int positions, int bands);
int bandLow(int band, int positions, int bands);
int bandHigh(int band, int positions, int bands);

// The notes strategy `id` renders from the stream the registered strategy receives (sorted by start, then pitch).
// Errors: orch.infeasible, orch.budget, orch.unknown_strategy.
Result<std::vector<Note>> orchestrationTextureStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng);

// Appends the six MG-246 strategies (ot_*). Called at the end of registerBuiltinStrategies.
void registerOrchestrationTextureStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::ot
