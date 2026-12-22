#pragma once
// MGL harmony-aware themes (MG-620). Contract: specs/620-mg-620-harmony-aware-themes/contracts/theme-follow.md.
// One implementation shared by the compiler, the validator (preview) and the plan lint: the theme/harmony-loop fit
// predicate, the strong-beat definition and the FOLLOW HARMONY realization of a tiled theme. Part of mg_core: no Qt,
// no I/O, deterministic.
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/harmony.h"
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
// chord stay. Relative (MG-2592): the theme is read against the tonic triad of `key` plus its diatonic seventh; a note on
// one of those pitch classes is that role (root, third, fifth, seventh) and lands on the same role of the sounding chord
// (its root nearest the note's reference root, then the chord's own third, fifth or seventh; the seventh of a triad is the
// root an octave up); any other note in the key's scale is k scale steps above the preceding role note and keeps those k
// steps from that note's realisation; a note outside the scale keeps its semitones from the preceding role note (the first
// notes before any role are measured from the reference root). Results are folded by octaves into 0..127. Starts,
// durations, velocities and motif ids are kept.
void followHarmony(std::vector<Note>& notes, const std::vector<ChordEvent>& chords, const MusicalTimeline& tl, const KeySignature& key,
                   FollowMode mode);

// The length of a theme and of the harmony loop of the section that plays it, in whole notes. Empty when the section has
// no harmony. One answer for themeLoopDiagnostics and for the repeat rule below.
struct ThemeLoop {
    Rational theme, loop;
    bool fits = true;  // themeFitsLoop
};
std::optional<ThemeLoop> themeLoopOf(const Document& doc, const ArrangementSection& sec, const std::string& theme, const std::vector<MotifNote>& notes,
                                     const MusicalTimeline& tl);

// MG-2796 (sound rules 2): a pitched theme without FOLLOW HARMONY that does not fit the harmony loop meets other chords in
// each repeat. The notes from index `repeatsFrom` on (the second and later statements) are snapped like FOLLOW HARMONY;
// the first statement stays as written. Returns the indices of the notes whose pitch changed.
bool repeatsLoopBlindly(const Document& doc, const TrackStmt& track, const ArrangementTrack& arranged, const ArrangementSection& sec,
                        const std::string& theme, const std::vector<MotifNote>& notes, const MusicalTimeline& tl);
std::vector<std::size_t> repeatsFollowHarmony(std::vector<Note>& notes, std::size_t repeatsFrom, const std::vector<ChordEvent>& chords,
                                              const MusicalTimeline& tl, const KeySignature& key);

// MG-3760: the tonic move of a modulation for one note: the key of the chord span in force at `tick` (the last span that starts at or
// before it); 0 when that span has no key, an unreadable key or the song tonic. d = (span tonic - song tonic) mod 12, then d > 6 -> d - 12
// and d == 6 -> -6 (the smaller way, a tritone down).
int keyChangeShift(const std::vector<ChordSpan>& spans, int songTonic, Tick tick);
// MG-3760 KEY_CHANGE FOLLOW: every note moves by keyChangeShift at its start, folded by octaves into 0..127. Starts, durations, velocities
// and motif ids are kept. Without spans in another key nothing changes.
void followKeyChanges(std::vector<Note>& notes, const std::vector<ChordSpan>& spans, int songTonic);

// Warnings "mgl.compile.theme_loop": once per (theme, harmony) where an active theme cell plays a theme that does not
// fit the loop of its section's harmony. Used by compile and preview so validation and compile agree.
std::vector<Diagnostic> themeLoopDiagnostics(const Document& doc, const Arrangement& a, const MotifResolution& motifs, const MusicalTimeline& tl);

}  // namespace mg::mgl
