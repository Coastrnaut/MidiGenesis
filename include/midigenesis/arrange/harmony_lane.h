#pragma once
// MG-439 harmony lane: chords and key changes aligned to bars and beats, plus previewed inspector edits. Qt-free, part
// of mg_core (module `arrange`). Contract: specs/439-mg-439-harmony-lane/contracts/harmony-lane.md.
//
// The lane is a read model of one song version (never stored). Chord edits address a chord by ChordRef: its index plus
// start, duration and symbol, and the song fingerprint it was taken from. Preview and commit refuse any reference that
// no longer matches (harmony.stale_reference); commit also refuses a changed song (harmony.stale_preview). Symbol
// edits reuse MG-111 edit::setChordSymbol (parse, lock refusal, Roman numeral cleared, authorized region). The studio
// commits through StudioDocument::apply as one undo step (MG-327 seam). Harmony edits never touch notes, tracks,
// sections or tempo.
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/core/time.h"
#include "midigenesis/generators/edit.h"

namespace mg::arrange {

std::string keyName(const KeySignature& k);                // "C major", "F# dorian"
KeySignature keyAtBar(const Composition& song, int bar);   // latest key change at or before `bar`, else song.key

struct ChordItem {
    std::size_t index = 0;  // index in Composition::chords
    Tick start = 0;
    Tick end = 0;
    MusicalPosition pos;    // bar/beat/tick of the start (0-based)
    int lengthBeats = -1;   // whole beats of the meter at the start bar, -1 if not a whole number
    std::string symbol;
    std::string roman;      // empty = unknown
    KeySignature key;       // key in force at the start bar
    std::string keyName;
    bool locked = false;
    bool overlaps = false;     // intersects another chord
    bool zeroLength = false;   // duration <= 0
    std::string description;   // "bar 5 beat 1, Dm7 (ii7), 8 beats, key C major[, locked][, overlaps another chord]"
};

struct KeyItem {
    int bar = 0;
    KeySignature key;
    std::string name;
    bool initial = false;  // the song key at bar 0 (not a key change)
};

struct HarmonyLane {
    std::string fingerprint;
    std::vector<ChordItem> chords;  // time order (start, then index)
    std::vector<KeyItem> keys;      // initial key first, then key changes by bar
    std::string text() const;       // one line per item; "No chords" when empty
};

HarmonyLane buildHarmonyLane(const Composition& song);

struct ChordRef {
    std::size_t index = 0;
    Tick start = 0;
    Tick duration = 0;
    std::string symbol;
    std::string fingerprint;
};
Result<ChordRef> chordRef(const Composition& song, std::size_t index);  // harmony.no_chord

enum class HarmonyEditKind : std::uint8_t { SetSymbol, SetSpan, AddChord, DeleteChord, SetLock, SetKeyChange, RemoveKeyChange };

struct HarmonyEdit {
    HarmonyEditKind kind = HarmonyEditKind::SetSymbol;
    ChordRef ref;            // SetSymbol, SetSpan, DeleteChord, SetLock
    std::string symbol;      // SetSymbol, AddChord
    int bar = 0;             // SetSpan, AddChord (0-based); SetKeyChange, RemoveKeyChange
    int beat = 0;            // SetSpan, AddChord (0-based, meter's denominator unit)
    int lengthBeats = 1;     // SetSpan, AddChord
    bool locked = false;     // SetLock
    KeySignature key;        // SetKeyChange (adds, or replaces the key change at `bar`; bar 0 changes the song key)
};

struct HarmonyPreview {
    std::string baseFingerprint;
    Composition result;
    std::string label;    // undo label
    std::string summary;  // readable change description
    edit::Region region;  // bars a later regeneration would be authorized to change (empty for lock/key edits)
};

// Errors: harmony.stale_reference, harmony.no_chord, harmony.locked, harmony.bad_symbol, harmony.bad_position,
// harmony.bad_length, harmony.overlap, harmony.bad_key, harmony.no_key_change, harmony.no_change.
Result<HarmonyPreview> previewHarmonyEdit(const Composition& song, const HarmonyEdit& e);
// harmony.stale_preview when the song changed since the preview; otherwise as previewHarmonyEdit. The song is
// unchanged on error and equals the preview's result on success.
Status commitHarmonyEdit(Composition& song, const HarmonyEdit& e, const std::string& expectedFingerprint);

}  // namespace mg::arrange
