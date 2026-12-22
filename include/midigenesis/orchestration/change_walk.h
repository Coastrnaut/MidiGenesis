#pragma once
// Change walk (MG-2498, extends MG-427). Contract: specs/2498-mg-2498-extends-mg-427-proposal-overlay/contracts/change-walk.md.
// The person walks through a stored candidate's note changes one by one, in musical order (bar, beat, track, then remove,
// change, add), each with a readable label and the MG-498 non-colour cue (+ added, x removed, ~ changed), and accepts
// or rejects each step. Applying commits only the accepted operations through the person's approval path: all accepted
// is the MG-329 approval of the exact candidate; a part is one person version built from the accepted operations,
// revalidated on the base (MG-362 checks) and approved against the proposal's base token and branch, so a moved head
// (ws.service.stale) or another branch (ws.bridge.branch) is refused before anything is written. The walk itself is not
// stored and the candidate never changes. Part of mg_core: no Qt, no network, no provider.
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/task_lifecycle.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

enum class WalkDecision { Undecided, Accepted, Rejected };
enum class WalkOpKind { Removed, Changed, Added };  // also the tie order at one bar, beat and track

struct WalkStep {
    std::size_t number = 0;  // 1-based, walk order
    WalkOpKind kind = WalkOpKind::Added;
    std::size_t op = 0;      // index into the patch list of this kind (add, remove or modify)
    StableId note = 0;       // removed and changed; 0 for added
    std::string track;
    int bar = 1, beat = 1;   // where it sounds after the change (before, for removed)
    std::string cue;         // "+", "x" or "~"
    std::string label;       // one readable line
    WalkDecision decision = WalkDecision::Undecided;
};

struct ChangeWalk {
    std::string candidate;  // record hash
    CandidateRecord record;
    NotePatch patch;
    std::vector<WalkStep> steps;
    std::size_t current = 0;  // 0-based index of the current step
    std::size_t accepted() const;
    std::size_t rejected() const;
    std::size_t undecided() const;
    std::string summary() const;  // "Step 2 of 5: ... (2 accepted, 1 rejected, 2 undecided)"
};

// Reads only. Errors: cand.*, ws.service.*, review.walk.empty (the proposal has no note operation).
Result<ChangeWalk> startChangeWalk(ws::WorkspaceService& song, std::string_view candidateRecordHash);
// Pure. Sets step `number` (1-based) and moves to the next undecided step after it (wrapping), or stays when none is
// left. Error review.walk.step (number outside 1..steps; decision Undecided is allowed to undo a choice).
Status decide(ChangeWalk& walk, std::size_t number, WalkDecision decision);
void nextUndecided(ChangeWalk& walk);  // to the next undecided step after the current one (wrapping); stays when none
void previous(ChangeWalk& walk);       // one step back; stays on the first
// The accepted operations as a note patch, in patch order.
NotePatch walkPatch(const ChangeWalk& walk);
// The applied version label: "<label> - " (when given) + "Walk of proposal <hash first 12>: accepted steps a, b of N".
std::string walkLabel(const ChangeWalk& walk, std::string_view label);

// The person applies the walk on their bridge. Refused, writing nothing, in this order: review.walk.not_permitted
// (caller not the person), review.walk.undecided, review.walk.empty (nothing accepted), review.walk.revalidate (the
// accepted part fails the proposal checks on the base), then the bridge and service (ws.bridge.branch,
// ws.service.stale, ws.service.locked, ws.service.read_only).
Result<ws::CommitResult> applyChangeWalk(ws::DocumentBridge& person, const ChangeWalk& walk, const TaskActor& caller, std::string_view label = {});

}  // namespace mg::orch
