#pragma once
// MG-1499 triplet variants audition. A passage of the song is cut out (moved to bar 1, with the tempo and meter at its
// start) and offered twice over the song's own straight beat: the triplet-lead variant moves each lead note's start to the
// nearest eighth-note triplet (beat / 3) and the triplet-percussion variant keeps the passage and adds a maracas part on
// every triplet. The audition renders both with the built-in offline synthesizer, one after the other with one second of
// silence between. The song is taken by const reference and nothing is written anywhere. Qt-free.
// Contract: specs/1499-mg-1499-evaluation-rhythm-musician-measure/contracts/triplet-audition.md
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/export/audio.h"

namespace mg::audio {

inline constexpr int kTripletPercussionKey = 70;  // General MIDI maracas
inline constexpr int kTripletAccentVelocity = 90;
inline constexpr int kTripletVelocity = 64;
inline constexpr double kTripletGapSeconds = 1.0;

struct TripletPassage {
    int firstBar = 0;  // 0-based
    int bars = 8;      // clipped to the song's end
};

struct TripletVariants {
    Composition lead;        // the passage with the lead parts on triplets
    Composition percussion;  // the passage as written plus the triplet percussion part
    int firstBar = 0, bars = 0;
    int leadMoved = 0;        // lead notes whose start changed
    int leadDropped = 0;      // lead notes dropped (a collision on one triplet position, or snapped to the passage end)
    int percussionAdded = 0;  // notes of the added part
};

struct TripletAudition {
    TripletVariants variants;
    Buffer audio;                       // lead variant, kTripletGapSeconds of silence, percussion variant
    double leadStartSeconds = 0.0;      // start of the lead variant in `audio`
    double percussionStartSeconds = 0.0;  // start of the percussion variant in `audio`
};

// Errors: audition.no_lead (no lead part), audition.no_beat (no drum part with notes in the passage),
// audition.bad_passage (firstBar outside the song or bars < 1).
Result<TripletVariants> tripletVariants(const Composition& song, const TripletPassage& passage = {});
// Both variants rendered with render(variant, opt) and joined; render errors are passed on.
Result<TripletAudition> tripletAudition(const Composition& song, const TripletPassage& passage = {}, const RenderOptions& opt = {});

}  // namespace mg::audio
