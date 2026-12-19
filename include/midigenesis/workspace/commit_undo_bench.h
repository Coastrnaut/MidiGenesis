#pragma once
// Commit and Undo bench (MG-1295). Contract: specs/1295-mg-1295-privacy-provider-performance-bench-musician-persist/
// contracts/commit-undo-bench.md. Times one edit of the person in three separate stages - preview (the edited song is
// built in memory), release-to-commit (DocumentBridge::edit returns with the version stored) and the person's Undo
// (DocumentBridge::undo) - and checks that Undo restores the original note multiset (ids ignored). The verdict names
// every stage over its budget, so a fast preview cannot hide a slow store or Undo. Stages may be replaced (plants
// only); the defaults use the shared workspace paths, never a fast path. Nothing is sent. Part of mg_core: no Qt.
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/document_bridge.h"

namespace mg::ws {

struct CommitUndoBudgets {
    double previewMs = 250.0;
    double commitMs = 15000.0;  // release-to-commit
    double undoMs = 15000.0;
};

// Replaceable stages (tests plant slow or broken ones). Empty = the shared path.
struct CommitUndoStages {
    std::function<Composition(const Composition& before)> preview;  // empty: the edit function itself
    std::function<Status(DocumentBridge&, Composition edited)> commit;
    std::function<Status(DocumentBridge&)> undo;
};

struct CommitUndoReport {
    double previewMs = 0, commitMs = 0, undoMs = 0;
    bool previewRan = false, commitRan = false, undoRan = false;
    std::size_t notes = 0;  // notes before the edit
    bool changedByEdit = false;
    bool restoredByUndo = false;
    int versionsAdded = 0;  // head changes seen (commit + undo: 2)
    std::string error;      // first error code, "" when none
    std::vector<std::string> overBudget;  // "preview" | "release-to-commit" | "undo"
    bool pass = false;
    std::string text;
};

// Sorted (track index, start, duration, pitch, velocity) of every note; ids excluded.
std::vector<std::uint64_t> noteMultiset(const Composition& c);

// Errors (Result): bench.edit.unchanged when the edit leaves the note multiset as it was (nothing is committed). Stage
// errors are reported in report.error (pass false). The timing verdict is applied only when enforceTiming.
Result<CommitUndoReport> measureCommitUndo(DocumentBridge& bridge, const std::function<Composition(const Composition&)>& edit,
                                           const CommitUndoBudgets& budgets = {}, const CommitUndoStages& stages = {},
                                           bool enforceTiming = true);

}  // namespace mg::ws
