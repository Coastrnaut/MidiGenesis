#pragma once
// MG-1062 (Round 8 F15-b): the motif step and the hard register of the context arm of selective regeneration. Runs
// after MG-1061's applyContext on the fresh notes of one track. The hook is the track's own notes in the region
// context's before window; the first fresh notes take its rhythm (onset offsets, lengths) and pitch steps from the
// generator's first pitch. A hard register allows only whole-motif octave shifts and octave folds of other notes; a
// conflict is a typed refusal (regen.context_conflict), never a silent relaxation. Qt-free.
// Contract: specs/1062-mg-1062-motif-continuity-constraint-conflict-fair/contracts/regen-context-motif.md.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/generators/region_context.h"

namespace mg::edit {

// The track's own notes with an onset in ctx.before's window, in onset order (empty when the side is unavailable).
std::vector<Note> motifHook(const Composition& c, const RegionContext& ctx);

struct MotifRequest {
    bool motif = false;
    std::optional<int> registerLow, registerHigh;
};

struct MotifApplication {
    int placed = 0;
    std::string unavailable;  // "" | no_hook | no_fresh_notes | song_start | empty_window (motif requested but not placed)
    int octaveShift = 0;      // semitones applied to the whole motif (multiple of 12)
    int folded = 0;           // other fresh notes moved by octaves into the register
    int leftOut = 0;          // fresh notes left out: after the placed motif's start span, or no register fit
    int retargeted = 0;       // final-beat note moved to the nearest chord tone inside the register (0 or 1)
};

// Applies the motif (when requested) and the register (when set) to `fresh` (one track, any order). Errors:
// regen.context_conflict when the motif fits the register in no octave, or when the last fresh note in the final beat
// is not a tone of the chord sounding at its onset and no chord tone within 6 semitones lies inside the register.
Result<MotifApplication> applyMotifAndRegister(std::vector<Note>& fresh, const std::vector<Note>& hook,
                                               const RegionContext& ctx, const MotifRequest& req,
                                               const TimeMap& timeMap);

}  // namespace mg::edit
