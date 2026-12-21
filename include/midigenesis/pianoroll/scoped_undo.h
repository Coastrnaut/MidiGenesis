#pragma once
// MG-1576 (CAP-0204 AC-4): passage and track undo that keeps later independent changes. Qt-free, part of mg_core
// (module `pianoroll`). Contract: specs/1576-mg-1576-piano-roll-musician-persist-part-4-of-4-part-4/contracts/scoped-undo.md.
//
// scopedUndo is a three-way merge of one past step (before -> after) into the current song: inside the scope (tracks,
// optional 1-based bar range) every note the step created, deleted or edited returns to its state before the step;
// with a whole-track scope the track settings the step changed return too. Everything else in `current` is kept. When a
// later change touched any of those notes or settings, or a restored note would overlap a later note of the same pitch
// on the same track, the whole undo is refused (pianoroll.undo_conflict) and nothing is produced.
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::roll {

struct UndoScope {
    std::vector<StableId> tracks;                 // at least one
    std::optional<std::pair<int, int>> bars;      // 1-based, inclusive; empty = the whole tracks
};

struct ScopedUndoResult {
    Composition song;
    int restored = 0;          // notes put back or reverted to their earlier state
    int removed = 0;           // notes the step had created
    int settingsRestored = 0;  // tracks whose settings returned
    std::string label;         // "Undo <step> in <tracks>[, bars a-b]"
};

// The step changed a note in the scope or, for a whole-track scope, a setting of a scope track.
bool touchesScope(const Composition& before, const Composition& after, const UndoScope& scope);

// Errors: pianoroll.undo_bad_scope, pianoroll.undo_track_missing, pianoroll.undo_nothing_in_scope,
// pianoroll.undo_conflict (lists up to 20 "<track> bar <B> pitch <P>" / "<track> settings" items, then a count),
// pianoroll.track_locked, pianoroll.note_locked.
Result<ScopedUndoResult> scopedUndo(const Composition& before, const Composition& after, const Composition& current,
                                    const UndoScope& scope, const std::string& stepLabel);

}  // namespace mg::roll
