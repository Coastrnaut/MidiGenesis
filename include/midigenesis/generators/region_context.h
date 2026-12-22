#pragma once
// MG-1061 (Round 8 F15-a): read-only region context around an MG-1059 scope, the context step of the context arm and
// the harmonic and rhythm join diagnostic. Reads one bar before the scope start and one bar after the scope end, clamped
// to the song; never changes the song. Descriptive only: no score, ranking or winner. Qt-free.
// Contract: specs/1061-mg-1061-read-only-regioncontext-harmonic-rhythm/contracts/region-context.md.
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/generators/edit.h"

namespace mg::edit {

struct ContextSide {
    bool available = false;
    std::string reason;                    // "" | song_start | song_end | empty_window
    Tick windowBegin = 0, windowEnd = 0;   // [begin, end)
    std::optional<ChordEvent> chord;       // before: sounding at the scope start; after: sounding at the scope end
    std::optional<Note> nearestNote;       // before: last own onset in the window; after: first own onset in it
    std::vector<Tick> otherOnsets;         // other tracks' onsets in the window, sorted, unique
};

struct RegionContext {
    RegenScope scope;
    StableId track = 0;
    TrackRole role = TrackRole::Other;
    ContextSide before, after;
    Tick finalBeatBegin = 0;                     // scope end - one beat (4 x PPQ / denominator of the last scope bar)
    std::vector<ChordEvent> finalBeatChords;     // chords sounding in [finalBeatBegin, scope end)
    bool unavailable() const { return !before.available && !after.available; }
};

RegionContext buildRegionContext(const Composition& c, const RegenScope& scope, StableId track);

// MG-2208: a chosen context section replaces the one-bar window of its side. `before` must end at or before the scope
// start and `after` start at or after the scope end (edit.cpp checks it); the edge chords are still read at the scope
// edges. With neither set this is the three-argument form, byte for byte.
struct ContextWindows {
    std::optional<std::pair<Tick, Tick>> before, after;  // [begin, end)
};
RegionContext buildRegionContext(const Composition& c, const RegenScope& scope, StableId track, const ContextWindows& windows);

struct JoinDiagnostic {
    // Harmonic (FR-003).
    std::string chordAtEnd = "no_chord";
    std::optional<Note> lastNote;          // last in-scope note of the track
    bool prepared = false;                 // lastNote's pitch class is a tone of the chord sounding at its onset
    std::optional<Note> nextNote;          // first note of the track at or after the scope end, in the after window
    bool resolved = false;                 // nextNote's pitch class is a tone of the chord sounding at its onset
    std::optional<int> interval;           // next - last, semitones
    // Rhythm (FR-004).
    std::optional<Tick> entryOffset;       // first in-scope onset - scope begin
    bool overlapsPickup = false;           // the first in-scope onset starts before a crossing note of the track ends
    std::optional<Tick> accentTick;        // earliest other-track onset in [end, end + one beat)
    std::optional<Tick> accentDistance;    // accentTick - last in-scope onset
    bool contextUnavailable = false;
};

JoinDiagnostic joinDiagnostic(const Composition& c, const RegenScope& scope, StableId track);
// One "name: value" line per field in a stable order.
std::string joinDiagnosticText(const JoinDiagnostic& d);

struct ContextApplication {
    int delayed = 0, dropped = 0, targetSkipped = 0;
    bool unavailable = false;
};

// FR-002: applies the context to the basic arm's fresh notes of one track (onset order not required). (a) Pickup: a
// fresh note starting before a crossing retained note of the track ends is delayed to that end when at least
// kMinCollisionRemainder ticks remain before the next fresh onset (else dropped). (b) The last fresh note, when it starts
// in the scope's final beat, moves to the nearest tone (ties lower) of the chord sounding at its onset, unless that
// leaves [low, high] or collides with a retained same-pitch note (target skipped). No retarget on drum tracks. (c) When
// both sides are unavailable nothing changes and `unavailable` is set.
ContextApplication applyContext(std::vector<Note>& fresh, const RegionContext& ctx, int low, int high,
                                const std::vector<Note>& retained);

}  // namespace mg::edit
