#pragma once
// MGL plan directive realization (MG-637, research EP-16). Contract:
// specs/637-mg-637-plan-directive-realization/contracts/directives.md.
// ENERGY a TO b, VARIATION, DEVELOPMENT, section TENSION and harmony CADENCE are realized by the compiler with the
// functions below; VOICING, and every case where a realized directive cannot act, are reported by one analysis shared by compile, preview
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
#include "midigenesis/mgl/harmony.h"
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

// Section TENSION (research mismatch item 14). d = clamp(tension, 0, 1) - 0.5, a = 2 |d|; no-op when d == 0 (TENSION 0.5 and
// a section without TENSION play the same notes). Dynamics: every velocity x (1 + 0.3 d), rounded, clamped 1..127.
// Pitch content (pitched roles only, never Drums or Percussion): round(0.5 a n) seeded notes among the eligible ones
// move to the nearest pitch in [low, high] that is, for d > 0, a tension tone within 2 semitones (a tone of `key`'s
// scale outside the sounding chord and the tonic triad) and, for d < 0, a stable tone within 5 semitones (a chord tone
// in the tonic triad, else any chord tone; tonic-triad tones when no chord sounds); the seeded direction is tried first. Eligible: notes not already of the target kind; Bass
// notes on a chord onset keep their pitch. No candidate, or a pitch already starting at the same tick: unchanged.
// Starts, durations and order are kept.
void applyTension(std::vector<Note>& notes, double tension, TrackRole role, const std::vector<ChordEvent>& chords, const KeySignature& key, int low, int high,
                  RandomStream rng);

// One realized CADENCE goal: the last chord span of the goal's harmony bar (every time a section plays that bar) and
// the chord span right before it in the same section (prevStart < 0 when none).
struct CadencePoint {
    std::string type;  // authentic, half, plagal, deceptive
    std::string harmony;
    Tick prevStart = -1;
    Tick start = 0;
    Tick end = 0;
    int root = 0;      // pitch class of the cadence chord's root
    int prevRoot = -1;
    std::vector<int> pitchClasses;  // cadence chord
};
std::vector<CadencePoint> cadencePoints(const Document& doc, const std::vector<ChordSpan>& spans);

// CADENCE on one engine cell's notes. Target pitch classes from the cadence chords: authentic and plagal: the final
// chord's root (the tonic); half: the dominant's root or fifth (scale degrees 5 and 2); deceptive: the tonic (the
// dominant's root + 5), else the final chord's root when the tonic is no tone of it. Lead, Winds and Brass (the line):
// the last note starting in the cadence chord moves to the nearest target pitch in [low, high] and is held to the chord
// end; for authentic and deceptive the note before it (inside the previous chord or the cadence chord) moves to the
// leading tone or scale degree 2 next to the arrival (the one closer to it). Bass: the first note in the cadence chord,
// and for authentic, plagal and deceptive the first note in the previous chord, move to the nearest root pitch.
// Other pitched roles: the notes starting at the cadence chord's onset put the target on top and the root at the
// bottom (two or more notes). Drums and Percussion: unchanged. A pitch already starting at the same tick: unchanged.
void applyCadence(std::vector<Note>& notes, const CadencePoint& cp, TrackRole role, int low, int high);

// Warnings kNoEffectCode, plan order: ENERGY a TO a; VARIATION 0, or VARIATION whose cells play no engine material (theme
// cells, muted or absent sections); DEVELOPMENT NONE, or DEVELOPMENT of a theme no engine-less active cell plays, or whose
// every playing section holds only one statement; every HARMONY VOICING; every HARMONY with CADENCE goals.
std::vector<Diagnostic> directiveNoEffectDiagnostics(const Document& doc, const Arrangement& a, const MotifResolution& motifs, const MusicalTimeline& tl);

}  // namespace mg::mgl
