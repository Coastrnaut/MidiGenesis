#pragma once
// MG-1495 audition with the accent grid shifted. Each track's accent pattern is the mean written velocity of its notes at
// each sixteenth position of the bar (per meter). The audition copy moves that pattern `shift` sixteenths later (earlier
// for a negative shift) by changing velocities only, never note times, and is rendered with the built-in offline
// synthesizer. The song is taken by const reference and nothing is written anywhere. Qt-free.
// Contract: specs/1495-mg-1495-evaluation-rhythm-musician-interact/contracts/accent-audition.md
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/export/audio.h"

namespace mg::audio {

struct AccentShiftCopy {
    Composition song;  // the shifted copy (velocities only differ from the input)
    int shift = 0;     // sixteenths, as asked
    int changed = 0;   // notes whose audition velocity differs from the written one
};

struct AccentAudition {
    Composition song;
    int shift = 0;
    int changed = 0;
    Buffer audio;
};

// v' = clamp(lround(v + P(s') - P(s)), 1, 127) with s = the note's sixteenth in its bar, s' = (s - shift) mod S (S
// sixteenths in that bar's meter), P the track's mean velocity at a position in that meter; v' = v when the track has no
// note at s'. Refuses audition.empty when the song has no note of positive length.
Result<AccentShiftCopy> accentShiftedCopy(const Composition& song, int shiftSixteenths);
// The copy rendered with render(copy, opt); render errors are passed on.
Result<AccentAudition> accentShiftAudition(const Composition& song, int shiftSixteenths, const RenderOptions& opt = {});

}  // namespace mg::audio
