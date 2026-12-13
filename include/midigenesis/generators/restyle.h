#pragma once
// MG-1473: restyling selected bars of a melody changes only those bars and keeps their motif relations. Inside the
// selection, a bar is related to the bar before it (also selected, same length) when both have the same onsets and
// durations relative to the bar start and every pitch moved by the same number of scale steps (0 = a repetition, else
// a sequence). The first bar of each chain of related bars is restyled with gen::vary (seeded; notes kept inside the
// bar), and each later bar of the chain is rebuilt from the bar before it by the same scale-step move, so a sequence
// stays a sequence. Notes outside the selected bars are returned exactly; new notes have id 0 (the caller gives ids),
// a restyled note keeps its id. Lead 2026-12-13: with every amount 0 the notes come back exactly; varied notes keep
// their durations (a held note is not cut at the bar line); a note the variation moves out of its bar is kept as it
// was (matched by note id); a rebuilt bar keeps its own velocities. Qt-free, deterministic from the seed.
#include <string>
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/core/result.h"
#include "midigenesis/generators/generators.h"

namespace mg::gen {

struct BarRelation {
    int bar = 0;    // the later bar (0-based)
    int steps = 0;  // scale steps from the bar before it (0 = repetition)
};

struct RestyleReport {
    std::vector<BarRelation> relations;  // found in the selection and kept
    std::vector<int> chainHeads;         // bars restyled with vary (0-based)
    int notesIn = 0, notesOut = 0;       // inside the selection
    int outsideKept = 0;                 // notes outside the selection, returned unchanged
    int keptOriginal = 0;                // notes the variation moved out of their bar, kept as they were
};

// The relation of bar `b` to bar `b - 1` in `notes`, if any (see above). Notes out of the key's scale prevent one.
std::optional<int> barRelation(const std::vector<Note>& notes, const Context& ctx, int b);

// Refusals: restyle.bad_bars (firstBar < 0 or lastBar < firstBar), restyle.locked (a locked note in the selection).
Result<std::vector<Note>> restyleBars(const std::vector<Note>& notes, const Context& ctx, int firstBar, int lastBar, const VariationOptions& options,
                                      RandomStream& rng, RestyleReport* report = nullptr);

}  // namespace mg::gen
