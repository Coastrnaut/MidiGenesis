#pragma once
// MGL harmony-aware themes (MG-620). Contract: specs/620-mg-620-harmony-aware-themes/contracts/theme-follow.md.
// One implementation shared by the compiler, the validator (preview) and the plan lint: the theme/harmony-loop fit
// predicate, the strong-beat definition and the FOLLOW HARMONY realization of a tiled theme. Part of mg_core: no Qt,
// no I/O, deterministic.
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/motif.h"
#include "midigenesis/mgl/timeline.h"

namespace mg::mgl {

// A theme of `theme` whole notes fits a harmony loop of `loop` whole notes when one is a whole multiple of the other
// (MG-619 lint.theme.loop_length semantics, extended to themes that are not whole bars). Non-positive lengths fit.
bool themeFitsLoop(const Rational& theme, const Rational& loop);

// Strong beat of the lab fit metric (docs/lab/songs/fit.py) and the lint: beat 1, plus beat 3 in a meter with
// numerator 4.
bool isStrongBeat(const MusicalTimeline& tl, Tick tick);

// True for an engine-less track that plays a THEME (or phrase) and declares FOLLOW HARMONY: the compiler realizes it.
bool followsHarmony(const TrackStmt& t);

// Rewrites the pitches of one cell's tiled theme notes (ordered by start) against the sounding chords:
// Snap (default): a strong-beat note that is not a chord tone moves to the nearest chord tone (ties: nearer the
// previous realized note, then lower). Transpose: every note moves by the diatonic steps from the key tonic to the
// chord root (smallest move, ties down); chord roots outside the scale move chromatically (-6..+5). Notes over no
// chord stay. Results are folded by octaves into 0..127. Starts, durations, velocities and motif ids are kept.
void followHarmony(std::vector<Note>& notes, const std::vector<ChordEvent>& chords, const MusicalTimeline& tl, const KeySignature& key,
                   FollowMode mode);

// Warnings "mgl.compile.theme_loop": once per (theme, harmony) where an active theme cell plays a theme that does not
// fit the loop of its section's harmony. Used by compile and preview so validation and compile agree.
std::vector<Diagnostic> themeLoopDiagnostics(const Document& doc, const Arrangement& a, const MotifResolution& motifs, const MusicalTimeline& tl);

}  // namespace mg::mgl
