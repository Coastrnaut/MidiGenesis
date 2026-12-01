#pragma once
// Branch switch (MG-382). Contract: specs/382-mg-382-branch-switch/contracts/branch-switch.md.
// Switching the active branch is view state of one studio window: it writes nothing to the song history (no version,
// head, name, work record or checkpoint). resolveSwitchTarget reads the verified head of the target and its MG-379
// undo/redo state; unknown and archived branches are refused. pendingWork lists, from one read snapshot, the work that
// belongs to a branch: unfinished sessions targeting it, their unfinished tasks, pending proposals whose candidate
// belongs to those tasks, and the branch's latest checkpoint with its draft keys. requireOrigin is the single
// cross-branch guard used by every approval path: work prepared for one branch is never applied to another, even when
// both heads are the same version (the revision token alone cannot tell them apart). Work recorded before MG-382 has
// no origin ("branch unknown") and keeps the existing stale check. Part of mg_core: no Qt, no network, no provider.
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

struct SwitchTarget {
    BranchRecord branch;
    Snapshot head;   // verified content of the branch head
    UndoState undo;  // MG-379 durable undo/redo state of that head
};
// Errors: ws.switch.unknown (no branch with that name or id), ws.switch.archived, ws.blob.*, ws.envelope.*, ws.store.*.
Result<SwitchTarget> resolveSwitchTarget(WorkspaceService& service, std::string_view branch);

struct PendingWork {
    BranchRecord branch;
    std::vector<WorkspaceSessionRecord> sessions;  // target = branch; active, paused or interrupted (creation order)
    std::vector<TaskRecord> tasks;                 // of those sessions; queued, running, waiting_review, failed,
                                                   // interrupted or uncertain (session order, then task order)
    std::vector<ProposalRecord> proposals;         // pending; proposal -> candidate -> task -> session targets the branch
    std::optional<CheckpointRecord> checkpoint;    // latest checkpoint of the branch
    std::vector<std::string> draftKeys;            // keys of that checkpoint's draft bundle, sorted
    bool empty() const { return sessions.empty() && tasks.empty() && proposals.empty() && draftKeys.empty(); }
};
inline constexpr std::size_t kMaxPendingProposalsScanned = 1000;
// One read snapshot; writes nothing. Errors: ws.switch.unknown, ws.store.*.
Result<PendingWork> pendingWork(WorkspaceService& service, std::string_view branch);

// Ok when `origin` is empty (branch unknown) or equals active.id. Error ws.bridge.branch naming both branches
// ("prepared for branch <originName or id>; the active branch is <active.name>"). Names and ids only.
Status requireOrigin(const BranchRecord& active, const std::optional<BranchId>& origin, std::string_view originName = {});

}  // namespace mg::ws
