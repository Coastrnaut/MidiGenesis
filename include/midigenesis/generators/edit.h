#pragma once
// Editing operations shared by the studio and CLI (MG-110..MG-113). Every operation honours locks.
#include <string>
#include <vector>

#include "midigenesis/generators/song.h"

namespace mg::edit {

Tick snapTick(Tick t, Tick grid);  // nearest grid line (grid <= 0 = no snap)

// ---------------- MG-110 note editing ----------------
Result<StableId> addNote(Composition& c, StableId track, Tick start, Tick duration, int pitch, int velocity);
Status moveNote(Composition& c, StableId track, StableId note, Tick deltaTicks, int deltaPitch, Tick snap = 0);
Status resizeNote(Composition& c, StableId track, StableId note, Tick newDuration, Tick snap = 0);
Status setVelocity(Composition& c, StableId track, StableId note, int velocity);
Status deleteNote(Composition& c, StableId track, StableId note);

// ---------------- MG-111 chords ----------------
struct Region { int startBar = 0; int endBar = 0; };  // [startBar, endBar)
// Replaces one chord's symbol (validated) keeping its timing; returns the only region authorised for regeneration.
Result<Region> setChordSymbol(Composition& c, std::size_t chordIndex, const std::string& symbol);

// ---------------- MG-112 track controls ----------------
std::vector<StableId> audibleTracks(const Composition& c);  // mute/solo semantics
Status setTrackProgram(Composition& c, StableId track, int program);
Status setTrackChannel(Composition& c, StableId track, int channel);  // drums stay on 9

// ---------------- MG-113 selective regeneration ----------------
struct RegenSpec {
    std::vector<StableId> tracks;   // tracks to regenerate (locked tracks are refused)
    int startBar = 0, endBar = 4;   // [startBar, endBar)
    std::uint64_t seed = 1;
    std::string strategy;           // empty = the track's recorded engine (or a role default)
};
struct RegenReport { int notesRemoved = 0; int notesAdded = 0; std::vector<std::string> log; };
// Only unlocked notes whose onset lies inside the region are replaced; new notes are clipped to the region end.
// Every event with an onset outside the region, every other track and every locked note stays byte-identical.
Result<RegenReport> regenerateRegion(Composition& c, const RegenSpec& spec);

}  // namespace mg::edit
