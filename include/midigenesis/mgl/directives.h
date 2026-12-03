#pragma once
// MGL plan directive realization (MG-637, research EP-16). Contract:
// specs/637-mg-637-plan-directive-realization/contracts/directives.md.
// ENERGY a TO b, VARIATION and DEVELOPMENT are realized by the compiler with the functions below; VOICING and CADENCE,
// and every case where a realized directive cannot act, are reported by one analysis shared by compile, preview
// (mgl validate, the studio MGL editor, MCP validate) and the plan lint, so every surface shows the same warning.
// Part of mg_core: no Qt, no I/O, deterministic.
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/motif.h"
#include "midigenesis/mgl/timeline.h"

namespace mg::mgl {

inline constexpr const char* kNoEffectCode = "mgl.compile.no_effect";

// Linear energy ramp over [s0, s1): e = e0 + (e1 - e0) * (start - s0) / (s1 - s0), clamped to 0..1; every velocity is
// scaled by (0.6 + 0.4 e) / (0.6 + 0.4 e0), rounded and clamped to 1..127. No-op when e0 == e1 or s1 <= s0.
void applyEnergyRamp(std::vector<Note>& notes, Tick s0, Tick s1, double e0, double e1);

// VARIATION `amount` (0..1) on one engine cell. Percussive: each velocity moves by rng.range(-r, r), r = round(20 * amount),
// clamped 1..127. Pitched: round(0.5 * amount * n) notes (seeded choice) move to the nearest other pitch within 7
// semitones and [low, high] that is a chord tone of the chord sounding at the note start (a tone of `key`'s scale when no
// chord sounds), preferring a seeded direction; no candidate, or a pitch already starting at the same tick: unchanged.
// Starts, durations and order are kept. No-op when amount <= 0.
void applyVariation(std::vector<Note>& notes, double amount, bool percussive, const std::vector<ChordEvent>& chords, const KeySignature& key,
                    int low, int high, RandomStream rng);

// One statement of a tiled theme: (pitch or rest, length in ticks).
using ThemeItem = std::pair<std::optional<int>, Tick>;

// Statement `statement` (0-based, within one section) of a theme with DEVELOPMENT `development`. Odd statements use the
// developed form: inversion (diatonic mirror around the first pitch), retrograde, retrograde_inversion, augmentation
// (lengths x2), diminution (lengths / 2, at least 1 tick), fragmentation (first ceil(n/2) items). sequential moves every
// statement by (statement mod 3) scale steps. none and unknown values: unchanged. Pitches are folded into 0..127.
std::vector<ThemeItem> developStatement(const std::vector<ThemeItem>& items, std::string_view development, int statement, const KeySignature& key);

// Warnings kNoEffectCode, plan order: ENERGY a TO a; VARIATION 0, or VARIATION whose cells play no engine material (theme
// cells, muted or absent sections); DEVELOPMENT NONE, or DEVELOPMENT of a theme no engine-less active cell plays, or whose
// every playing section holds only one statement; every HARMONY VOICING; every HARMONY with CADENCE goals.
std::vector<Diagnostic> directiveNoEffectDiagnostics(const Document& doc, const Arrangement& a, const MotifResolution& motifs, const MusicalTimeline& tl);

}  // namespace mg::mgl
