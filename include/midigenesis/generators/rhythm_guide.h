#pragma once
// MG-1063 (Round 8 F18-a): the opt-in cross-role rhythm seam. A RhythmGuide is an immutable value copy of the actual
// kick onsets (GM 35/36) over a half-open absolute tick span [spanStart, spanEnd); the guided bass operation
// bi_kick_guided version 1 reads only that guide and the normal strategy input (chords, key, register, span). It
// places a chord-root bass note on every accented kick, keeps other kicks as shared onsets with probability
// (1 - space) and adds round(energy x free) complementary notes per bar on off-beat eighths with no kick. swingNotes
// delays the off-beat eighth of each pair to beat start + round(beat x ratio). Pure C++20, deterministic, Qt-free.
// Contract: specs/1063-mg-1063-rhythm-guide-swing-accents/contracts/rhythm_guide.md.
//
// Provenance: general groove concepts (kick-bass lock, swing ratio); original rules, no transcribed part.
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen {

inline constexpr const char* kGuidedBassId = "bi_kick_guided";
inline constexpr int kGuidedBassVersion = 1;
inline constexpr int kGuideAccentVelocity = 100;  // an onset at or above this velocity is an accent

struct GuideOnset {
    Tick tick = 0;
    int velocity = 0;
    bool accent = false;  // on a beat of the time map, or velocity >= kGuideAccentVelocity
};

struct RhythmGuide {
    std::string role = "kick";
    Tick spanStart = 0, spanEnd = 0;  // half-open
    std::vector<GuideOnset> onsets;   // sorted, unique ticks (a duplicate tick keeps the loudest velocity)
};

// Refusals: rhythm_guide.bad_span (end <= start or start < 0), rhythm_guide.bad_tick (a note with a negative start),
// rhythm_guide.empty (no kick note starting inside the span).
Result<RhythmGuide> makeRhythmGuide(const std::vector<Note>& notes, const TimeMap& tm, Tick spanStart, Tick spanEnd);

struct GuidedBassControls {
    double energy = 0.5;  // 0..1: complementary density and velocity
    double space = 0.25;  // 0..1: share of non-accented kicks left without a bass note
};

// bi_kick_guided/1. Refusals: rhythm_guide.bad_control, rhythm_guide.span_mismatch (guide span != input span),
// bass_interaction.infeasible (fewer than 2 bars or a register under 15 semitones).
Result<std::vector<Note>> guidedBass(const RhythmGuide& guide, const StrategyInput& in, const GuidedBassControls& controls,
                                     RandomStream& rng);

// Swing of eighth pairs: an onset exactly half a beat after a beat start moves to beat start + round(beat x ratio);
// a moved note keeps its end when that end is after the new start, else keeps its duration. ratio in [0.5, 0.75].
// Refusals: rhythm.swing_ratio, rhythm.bad_tick (negative start).
Result<std::vector<Note>> swingNotes(const std::vector<Note>& notes, const TimeMap& tm, double ratio);

}  // namespace mg::gen
