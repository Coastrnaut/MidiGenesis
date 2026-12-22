#pragma once
// MG-3485: the comparison of two revisions' scores in three lists, so an edit of one kind shows in its own list only.
//   notes      what is played: added and removed notes, pitch, track, start or length moved beyond the tolerance
//   notation   how it is written: key and key changes (they decide spelling), metre, ties across bar lines of an
//              otherwise unchanged note
//   expression how it is played: velocity, release velocity, articulation, controllers per track, tempo, start or
//              length moved by at most the tolerance (a 64th note: ticks per quarter / 16)
// Notes are matched by stable id, as in the MG-383 version diff (unchanged). Pure; part of mg_core: no Qt, no network.
#include <string>
#include <vector>

#include "midigenesis/core/score.h"

namespace mg::ws {

struct ListEntry {
    std::string field;    // see the header comment; e.g. pitch, key, meters, ties, velocity, controllers, timing_start
    StableId note = 0;    // 0 when the entry is not about one note
    StableId track = 0;   // 0 when the entry is not about one track
    std::string text;     // plain description with the values before and after
    bool operator==(const ListEntry&) const = default;
};

struct ThreeListDiff {
    std::vector<ListEntry> notes, notation, expression;  // each sorted by note, track, field
    bool empty() const { return notes.empty() && notation.empty() && expression.empty(); }
    std::string summary() const;  // "notes N, notation N, expression N"
};

// The small-timing tolerance of a song: a sixteenth of its ticks per quarter (at least 1).
Tick smallTimingTolerance(const Composition& c);

// `from` is the older side, `to` the newer side. Never fails.
ThreeListDiff compareThreeLists(const Composition& from, const Composition& to);

}  // namespace mg::ws
