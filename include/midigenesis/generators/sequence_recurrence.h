#pragma once
// MG-3643 recurrence by transposed sequence, variety-safe: the catalogue engine `seq_recurrence` (melody, Lead) states
// a varied five-note cell (four intervals, exactly `variety` distinct interval sizes, no repeated pitch) as a melodic
// sequence moving by `seq_step` scale degrees. A statement is the exact transposition of the first statement when that
// stays in the key and register near its scale-step target, otherwise the tonal (scale-step) transposition; every
// note is in the key. Melodic sequence (real and tonal sequence) is a textbook concept; original implementation.
// Pure C++20, deterministic, no Qt. See specs/3643-mg-3643-recurrence-sequence-operator.
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::seqrec {

// The cell as scale-degree offsets from its first note (5 entries, first 0) for this input and seed: the first of the
// 4096 signed step patterns (steps of 1..4 degrees, both directions, cell span at most 7 degrees), scanned from one
// seeded start, whose first statement has exactly `variety` distinct interval sizes.
std::vector<int> drawCell(const StrategyInput& in, RandomStream& rng);

// Appends `seq_recurrence`. Called from registerBuiltinStrategies.
void registerSequenceRecurrenceStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::seqrec
