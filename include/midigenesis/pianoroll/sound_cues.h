#pragma once
// MG-2218 sound cues of the layered piano roll. Qt-free, part of mg_core.
// A listening position steps through time on one track. Each place it reaches is locked, a note or a rest, and each kind
// has its own short sound. Contract: specs/2218-mg-2218-rs-017-residual-no-sonification-or-earcon-code-in-src-git-gr/.
#include <cstdint>
#include <optional>
#include <string>

#include "midigenesis/core/score.h"
#include "midigenesis/export/audio.h"
#include "midigenesis/pianoroll/snap.h"

namespace mg::roll {

enum class PlaceKind : std::uint8_t { Locked, Note, Rest };

struct Place {
    PlaceKind kind = PlaceKind::Rest;
    Tick start = 0, end = 0;  // [start, end), one step
    StableId trackId = 0;
    StableId noteId = 0;  // the first note that sounds here (also under a lock); 0 = none
    int pitch = 0;        // of that note
};

// What the step [start, end) of a track holds. Locked wins over note, note over rest. Locked is a locked track, a locked
// note that sounds here, a region lock of the track that protects notes, or a locked section. When the stored region
// locks cannot be read, every place is locked (as in the rest of the studio). nullopt: no such track.
std::optional<Place> placeAt(const Composition& c, StableId trackId, Tick start, Tick end);

// End of the last note, chord or section of the song.
Tick songEndTick(const Composition& c);
// The step that holds `at`, and the start of the next (+1) or previous (-1) step; nullopt before 0 and at the song's end.
// A step is one grid step with snapping on, else one beat.
TickRange stepAround(const Composition& c, const SnapSettings& snap, Tick at);
std::optional<Tick> listenStep(const Composition& c, const SnapSettings& snap, Tick at, int direction);

// "Bar 2 beat 1: note C4 (60).", "Bar 2 beat 2: rest.", "Bar 5 beat 1: locked." or "..: locked, note C4 (60)."
std::string placeText(const Composition& c, const Place& p);

// The sound of a kind: stereo, at most kMaxCueSeconds long, silent at both ends. They differ in the number of tones and in
// length, not only in pitch.
inline constexpr double kMaxCueSeconds = 0.25;
audio::Buffer cueSound(PlaceKind kind);

}  // namespace mg::roll
