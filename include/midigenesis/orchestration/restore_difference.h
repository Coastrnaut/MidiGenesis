#pragma once
// MG-3494: the note difference after an undo, a redo or a reject. Contract:
// specs/3494-mg-3494-undo-note-difference/contracts/restore-difference.md. Computed when asked from the two stored
// versions (or the proposal's base and result): added, removed and changed note ids, each sorted ascending and disjoint.
// A changed note keeps its id and differs in track, start, pitch, duration or velocity (the MG-498 note diff); a note
// whose only change is its articulation or motif tag is not listed. Reads only: no write, no provider, no window. Part
// of mg_core: no Qt, no network.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

enum class RestoreAction { Undo, Redo, Reject };
std::string_view restoreActionName(RestoreAction a);  // undo | redo | reject

struct RestoreDifference {
    RestoreAction action = RestoreAction::Undo;
    std::string before, after;  // revision ids (undo, redo); "base" and "result" for a reject
    bool applied = true;        // false for a reject: the difference was turned down, the song is unchanged
    std::vector<StableId> added, removed, changed;
    bool empty() const { return added.empty() && removed.empty() && changed.empty(); }
};

// `revision` is the version the undo or redo wrote; the difference runs from its first parent (the head just before)
// to it. The action is the caller's word; the stored kind is not checked. Errors: ws.service.*, ws.blob.*,
// orch.restore_diff.parent (a first version: nothing to compare), pianoroll.proposal_*.
Result<RestoreDifference> undoDifference(ws::WorkspaceService& service, std::string_view revision, RestoreAction action);

// The difference a rejected proposal would have made, from its base to its result; applied = false. Errors:
// orch.restore_diff.unknown (no such proposal), orch.restore_diff.state (not rejected), pianoroll.proposal_*.
Result<RestoreDifference> rejectDifference(const edit::ProposalSet& set, edit::ProposalId id);

// The same for a proposal stored in the song (MG-5376): from the version it was made on to its candidate, whatever main is now;
// before and after are these two versions. The caller has decided that it is rejected. Errors: ws.service.*, ws.blob.*, ws.envelope.*.
Result<RestoreDifference> rejectDifference(ws::WorkspaceService& service, std::string_view baseRevision, std::string_view candidateRevision);

// The field `note_difference` of the studio commands: {action, before, after, applied, added, removed, changed}, or {action, error:
// {code, message}} when the versions could not be read.
Json noteDifferenceJson(RestoreAction action, const Result<RestoreDifference>& difference);

}  // namespace mg::orch
