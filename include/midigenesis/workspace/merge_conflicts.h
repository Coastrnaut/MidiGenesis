#pragma once
// Three-way conflict contract (MG-385). Contract: specs/385-mg-385-three-way-conflict-ui-contract/contracts/conflict-contract.md.
// The view model every front end (studio dialog, command line, assistant) uses for the conflicts of a staged MG-384
// merge: one row per conflict with stable key "<kind>:<identity>", a plain title, and the base (common ancestor),
// current (target branch) and incoming (alternative) values rendered as text, plus the resolution options that are
// allowed for that row. Rows are in the deterministic MG-384 order, so equal inputs always give the same conflict set.
// Resolving applies the person's choice per row - keep current, take incoming, take base, or a manual value - to the
// staged envelope and re-checks locks; plan and lock rows only allow "keep current" (the plan is never merged and locks
// are changed only by unlocking first). The result is a new staged merge (nothing is written) that commitMerge accepts
// once no conflict remains. Without the common ancestor there is no view at all (ws.merge.no_ancestor from MG-384).
// Part of mg_core: no Qt, no network.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/selective_merge.h"

namespace mg::ws {

enum class ConflictChoice { KeepCurrent, TakeIncoming, TakeBase, Manual };
std::string_view conflictChoiceName(ConflictChoice c);  // keep_current | take_incoming | take_base | manual

struct ConflictRow {
    std::string key;                       // "<kind>:<identity>" (unique within a staged merge)
    MergeItemKind kind = MergeItemKind::Note;
    std::string title;                     // e.g. "Note 42 (track 3)", "Chord at tick 1920", "Plan"
    std::string reason;                    // MG-384 reason code
    std::string reasonText;                // plain sentence
    std::string baseText, currentText, incomingText;  // "(absent)" when the item does not exist on that side
    std::vector<ConflictChoice> options;   // allowed choices, KeepCurrent first
};

// Rows of every conflict, in the staged order. Never fails.
std::vector<ConflictRow> conflictRows(const StagedMerge& staged);
// Plain one-line rendering of one side of an item.
std::string describeMergeValue(MergeItemKind kind, const MergeValue& v);

struct ConflictResolution {
    std::string key;
    ConflictChoice choice = ConflictChoice::KeepCurrent;
    std::optional<MergeValue> manual;  // Manual only: the value to use (absent value = remove the item)
};

// Applies one resolution per conflict (every conflict must be resolved exactly once). Errors: ws.merge.resolution
// (unknown, duplicate or missing key; option not allowed for the row; manual value of another kind), ws.merge.track
// (a note placed on a track that is not in the result), ws.envelope.*. A choice that would change locked material is
// reported again as a lock conflict in the returned staged merge (commit stays refused).
Result<StagedMerge> resolveConflicts(const StagedMerge& staged, const std::vector<ConflictResolution>& resolutions);

}  // namespace mg::ws
