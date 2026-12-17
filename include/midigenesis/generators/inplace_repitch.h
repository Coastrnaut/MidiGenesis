#pragma once
// MG-3645 in-place re-pitch mode: the voice-leading (vl_*), search (search_*), expectation (expect_*) ops and the motif_*
// ops without an existing-part adapter re-pitch existing notes in place. The op runs on the section as a guide; each
// existing note takes a guide pitch (rank within its onset group, or the nearest guide pitch for a single note), snapped
// to the key. Onsets, velocities, order and count never change; a duration changes only when an earlier note on the
// same pitch would overlap a later one (trimmed to the later onset). Pure C++20, deterministic, no Qt.
// See specs/3645-mg-3645-chart-morph-inplace-repitch.
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen {

// The 29 op ids of the in-place mode, sorted.
const std::vector<std::string>& repitchIds();
bool repitchEditor(const std::string& id);

// Re-pitches `notes` (all inside the section of `input`) with op `id`. `input.params` are the op's validated
// parameters; `input.low`/`input.high` are ignored (the register comes from the notes). Refusal: edit.repitch.
Result<std::vector<Note>> repitchInPlace(const GeneratorRegistry& registry, const std::string& id, const std::vector<Note>& notes,
                                         StrategyInput input, RandomStream& rng);

}  // namespace mg::gen
