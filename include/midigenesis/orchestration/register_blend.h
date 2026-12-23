#pragma once
// Register blend diagnosis (MG-2396, extends MG-246 orchestration textures; contract specs/2396-mg-2396-extends-mg-246-
// orchestration-textures/contracts/register-blend.md). Finds cross-track register collisions with the rule of the metric
// arrangement.register_collisions (two pitched tracks, notes overlapping in time within 2 semitones), one finding per
// track pair and bar (the bar where the later note starts), and shows a collision as an intentional blend when a
// declaration names both tracks (either order) and covers the bar. With no declarations every collision is flagged and
// the involved notes equal the metric's count; the metric itself is unchanged. Read only; mg_core: no Qt, no network.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::orch {

inline constexpr const char* kRegisterBlendSchema = "mg.register_blend_diagnosis/1";

struct BlendDeclaration {
    std::string trackA, trackB;          // exact track names, distinct
    std::optional<int> firstBar, lastBar;  // 1-based inclusive; both or neither
};

// [{"tracks":[a,b],"bars":[first,last]?}] -> declarations. Errors orch.blend.malformed, orch.blend.bars.
Result<std::vector<BlendDeclaration>> blendDeclarationsFromJson(const Json& list);

// {schema, collisions, blends, involved_notes, findings:[{bar, tracks, note_ids, status, declaration?}], lines}.
// Errors orch.blend.track (unknown, unpitched or shared name), orch.blend.pair (one track twice), orch.blend.bars.
Result<Json> registerBlendDiagnosis(const Composition& song, const std::vector<BlendDeclaration>& blends);

}  // namespace mg::orch
