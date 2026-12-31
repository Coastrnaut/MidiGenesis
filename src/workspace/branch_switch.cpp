// Branch switch (MG-382). See include/midigenesis/workspace/branch_switch.h.
#include "midigenesis/workspace/branch_switch.h"

#include <algorithm>
#include <set>

#include "midigenesis/workspace/plan_bridge.h"

namespace mg::ws {

namespace {

Result<BranchRecord> findSwitchBranch(WorkspaceService& service, std::string_view branch) {
    auto all = service.branches();
    if (!all.ok()) return all.error();
    for (const auto& b : all.value())
        if (b.name == branch || b.id.str() == branch) return b;
    return Error{"ws.switch.unknown", "there is no branch named '" + std::string(branch.substr(0, 128)) + "'"};
}

bool unfinishedSession(SessionStatus s) {
    return s == SessionStatus::Active || s == SessionStatus::Paused || s == SessionStatus::Interrupted;
}

bool unfinishedTask(TaskStatus s) {
    switch (s) {
        case TaskStatus::Queued:
        case TaskStatus::Running:
        case TaskStatus::WaitingReview:
        case TaskStatus::Failed:
        case TaskStatus::Interrupted:
        case TaskStatus::Uncertain: return true;
        default: return false;
    }
}

}  // namespace

Result<SwitchTarget> resolveSwitchTarget(WorkspaceService& service, std::string_view branch) {
    auto b = findSwitchBranch(service, branch);
    if (!b.ok()) return b.error();
    if (b->archived) return Error{"ws.switch.archived", "branch '" + b->name + "' is archived and cannot be made active"};
    auto snap = service.snapshot(b->id.str());
    if (!snap.ok()) return snap.error();
    auto undo = service.undoState(b->id.str());
    if (!undo.ok()) return undo.error();
    return SwitchTarget{b.value(), std::move(snap).take(), undo.value()};
}

Result<PendingWork> pendingWork(WorkspaceService& service, std::string_view branch) {
    auto b = findSwitchBranch(service, branch);
    if (!b.ok()) return b.error();
    PendingWork out;
    out.branch = b.value();
    {
        auto rd = service.store().read();
        if (!rd.ok()) return rd.error();
        StoreReader& r = *rd.value();
        auto sessions = r.sessions();
        if (!sessions.ok()) return sessions.error();
        std::set<std::string> ownSessions;
        for (const auto& s : sessions.value()) {
            if (s.branch != out.branch.id || !unfinishedSession(s.status)) continue;
            ownSessions.insert(s.id.str());
            out.sessions.push_back(s);
            auto tasks = r.tasks(s.id);
            if (!tasks.ok()) return tasks.error();
            for (const auto& t : tasks.value())
                if (unfinishedTask(t.status)) out.tasks.push_back(t);
        }
        // Pending proposals of every session targeting the branch (finished sessions included: a pending proposal is
        // still pending work of its branch).
        auto proposals = r.proposals(ProposalStatus::Pending, kMaxPendingProposalsScanned);
        if (!proposals.ok()) return proposals.error();
        for (const auto& p : proposals.value()) {
            auto c = r.candidate(p.candidate);
            if (!c.ok()) return c.error();
            if (!c.value()) continue;
            auto t = r.task(c.value()->task);
            if (!t.ok()) return t.error();
            if (!t.value()) continue;
            auto s = r.session(t.value()->session);
            if (!s.ok()) return s.error();
            if (s.value() && s.value()->branch == out.branch.id) out.proposals.push_back(p);
        }
        auto cp = r.latestCheckpoint(out.branch.id);
        if (!cp.ok()) return cp.error();
        out.checkpoint = cp.value();
    }  // the read snapshot is released before the draft bundle is read (one open transaction per connection)
    if (out.checkpoint) {  // MG-4387: an older checkpoint may hold them
        auto drafts = latestDrafts(service, out.branch.id.str());
        if (!drafts.ok()) return drafts.error();
        for (const auto& [k, v] : drafts.value().all()) out.draftKeys.push_back(k);
        std::sort(out.draftKeys.begin(), out.draftKeys.end());
    }
    return out;
}

Status requireOrigin(const BranchRecord& active, const std::optional<BranchId>& origin, std::string_view originName) {
    if (!origin || *origin == active.id) return okStatus();
    const std::string from = originName.empty() ? origin->str() : std::string(originName.substr(0, 128));
    return Status::fail("ws.bridge.branch", "this work was prepared for branch '" + from + "'; the active branch is '" + active.name +
                                                "'. Switch to that branch to review or apply it.");
}

}  // namespace mg::ws
