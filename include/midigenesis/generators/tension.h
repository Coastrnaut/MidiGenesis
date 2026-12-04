#pragma once
// Section tension realization shared by the MGL compiler (ENGINE cells) and the song engine (composeSong sections).
// Research paper/code mismatch item 14; owner feature MG-637. Part of mg_core: no Qt, no I/O, deterministic.
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/core/score.h"

namespace mg::gen {

// Neutral section tension: a section without a declared tension, and one declaring exactly this value, play the same notes.
inline constexpr double kNeutralTension = 0.5;

// Section tension on one track's notes in one section. d = clamp(tension, 0, 1) - 0.5, a = 2 |d|; no-op when d == 0
// (or NaN). Dynamics: every velocity x (1 + 0.3 d), rounded, clamped 1..127. Pitch content (pitched roles only, never
// Drums or Percussion): round(0.5 a n) seeded notes among the eligible ones move to the nearest pitch in [low, high]
// that is, for d > 0, a tension tone within 2 semitones (a tone of `key`'s scale outside the sounding chord and the
// tonic triad) and, for d < 0, a stable tone within 5 semitones (a chord tone in the tonic triad, else any chord tone;
// tonic-triad tones when no chord sounds); the seeded direction is tried first. Eligible: notes not already of the
// target kind; Bass notes on a chord onset keep their pitch. No candidate, or a pitch already starting at the same
// tick: unchanged. Starts, durations and order are kept.
void applyTension(std::vector<Note>& notes, double tension, TrackRole role, const std::vector<ChordEvent>& chords, const KeySignature& key, int low, int high,
                  RandomStream rng);

}  // namespace mg::gen
