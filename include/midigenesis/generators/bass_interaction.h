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
// MG-1543: an independent bass line over a root line's rhythm (contract:
// specs/1543-mg-1543-generation-engines-musician-create-part-2-of-2/contracts/mg-1543.md). Starts, durations and
// velocities are copied (notes sorted by start); only pitches change, inside [in.low, in.high]. A note's chord is the
// chord at its start, or for an anticipation (a later chord starts while it sounds) that later chord. The first note
// under a chord takes the root pitch class nearest the previous note; the others the nearest non-root chord tone (the
// next nearest when it would repeat the previous pitch). If every pitch still equals the root line, one note takes a
// non-root chord tone. Notes under no chord keep their pitch. Deterministic (no random draws).
// Errors: bass_interaction.infeasible when low > high.
Result<std::vector<Note>> independentBassLine(const std::vector<Note>& rootLine, const StrategyInput& in);

// MG-1063: the pitch rules of the six strategies, shared with the guided bass bi_kick_guided/1 (rhythm_guide.h);
// behaviour unchanged. Nearest pitch of class pcl in [lo, hi] (ties: lower), the chord root class at t (key tonic
// without a chord), and a seeded chord tone within maxDist of ref (fallback: the nearest chord tone).
int nearestPitchOfClass(int target, int pcl, int lo, int hi);
int chordRootClass(const StrategyInput& in, Tick t);
int seededChordToneNear(const StrategyInput& in, Tick t, int ref, int maxDist, RandomStream& rng);

// Appends the six MG-234 strategies (bi_*). Called at the end of registerBuiltinStrategies.
void registerBassInteractionStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::bassint
