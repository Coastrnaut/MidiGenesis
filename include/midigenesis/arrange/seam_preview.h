#pragma once
// MG-3021 seam edit preview: four takes of the bar(s) before one section seam, each changed in one dimension only, to
// be auditioned over the same window with the song's instruments and levels. Qt-free, part of mg_core (module
// `arrange`). Contract: specs/3021-mg-3021-cap-arrangement-structure-seam-edit-preview-eng/contracts/seam-preview.md.
//
// Takes, in this order: untouched (the song), tension (pitch and length of the last note of each unlocked pitched track
// in the window: the nearest pitch whose pitch class is a semitone below or a whole tone above the arrival root, held to
// end at the seam), texture (velocities in the window rise toward the seam and are never lowered; drum tracks get a
// snare on each free eighth of the last beat), combined (texture over tension). Read-only on the song. Generic
// transition devices; no seam metric (held-out guard) is read.
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::arrange {

inline constexpr const char* kSeamPreviewSchema = "midigenesis.seam_preview/1";
inline constexpr int kSeamFillPitch = 38;      // GM acoustic snare
inline constexpr int kSeamFillVelocity = 100;
inline constexpr double kSeamVelocityRise = 0.25;  // velocity factor at the seam: 1 + 0.25

struct SeamPreviewOptions {
    int seam = 1;        // 1 <= seam < sections: the start of section seam + 1
    int windowBars = 1;  // 1..4 bars before the seam are edited
};

enum class TakeKind { Untouched, Tension, Texture, Combined };
const char* takeKindName(TakeKind k);  // untouched | tension | texture | combined

struct TrackChange {
    StableId track = 0;
    std::string name;
    int pitch = 0, length = 0, velocity = 0, onset = 0, added = 0, removed = 0;
    bool locked = false;     // left unchanged: track lock, notes region lock over the window
    int approachPitch = -1;  // tension and combined: the moved note's new pitch; -1 when no note moved
};

struct Take {
    TakeKind kind = TakeKind::Untouched;
    Composition song;
    std::vector<TrackChange> tracks;  // song track order
    TrackChange totals;               // sums (track 0, name "")
    Tick auditionStart = 0, auditionEnd = 0;
};

struct SeamPreview {
    int seam = 1;
    std::string fromSection, toSection;
    Tick seamTick = 0, windowStart = 0, auditionStart = 0, auditionEnd = 0;
    int arrivalRoot = 0;  // pitch class: root of the chord sounding at the seam, else the key tonic
    std::vector<Take> takes;
};

// Errors: seam.no_seam (fewer than 2 sections), seam.range, seam.window (bars outside 1..4 or before the song start),
// seam.locked (a locked section reaches into the window), region.malformed.
Result<SeamPreview> seamEditPreview(const Composition& song, const SeamPreviewOptions& options = {});

// The take's notes that sound in [start, end), cut to it, at their song ticks; everything else of the song kept.
Composition auditionCopy(const Composition& take, Tick start, Tick end);

// The oracle: "" when `p` is a correct preview of `song`, else "take <kind>: <rule>" for the first broken rule
// (order, untouched, settings, outside_window, locks, tension_dimension, texture_dimension, velocity_lowered, combined,
// audition_window).
std::string checkSeamPreview(const Composition& song, const SeamPreview& p);

// midigenesis.seam_preview/1; `files` and `sha256` per take are filled in by the caller when written.
Json seamPreviewToJson(const SeamPreview& p);

}  // namespace mg::arrange
