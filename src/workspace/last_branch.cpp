// Last viewed branch (MG-1643 AC-2). Contract:
// specs/1643-mg-1643-song-workspace-musician-present-part-2-of-2/contracts/recovery-and-history.md (research R2).
#include "midigenesis/workspace/last_branch.h"

#include <optional>

#include "midigenesis/workspace/branch_switch.h"

namespace mg::ws {

Status recordLastBranch(WorkspaceService& service, const BranchId& branch) {
    auto branches = service.branches();
    if (!branches.ok()) return branches.error();
    bool known = false;
    for (const auto& b : branches.value()) known = known || b.id == branch;
    if (!known) return Status::fail("ws.switch.unknown", "no branch '" + branch.str() + "'");
    return service.setViewPreference(kLastBranchScope, kLastBranchKey, branch.str());
}

Result<ReopenView> reopenBranch(WorkspaceService& service) {
    using R = Result<ReopenView>;
    auto branches = service.branches();
    if (!branches.ok()) return branches.error();
    std::optional<BranchRecord> main;
    for (const auto& b : branches.value())
        if (b.kind == BranchKind::Main && !main) main = b;
    if (!main) return R::fail("ws.service.branch", "the song has no main branch");
    auto none = [&] { return ReopenView{*main, false, "No branch was recorded; main is open."}; };
    auto recorded = service.viewPreference(kLastBranchScope, kLastBranchKey);
    if (!recorded.ok()) return recorded.error();
    if (!recorded.value() || recorded.value()->empty()) return none();
    std::optional<BranchRecord> last;
    for (const auto& b : branches.value())
        if (b.id.str() == *recorded.value()) last = b;
    if (!last) return none();
    if (last->archived) return ReopenView{*main, false, last->name + " is archived; main is open."};
    if (last->id == main->id) return ReopenView{*main, true, "Opened on " + main->name + " (last viewed)."};
    // The head must read and verify (MG-382 target); an unreadable branch is not opened.
    if (auto target = resolveSwitchTarget(service, last->id.str()); !target.ok()) return none();
    return ReopenView{*last, true, "Opened on " + last->name + " (last viewed)."};
}

}  // namespace mg::ws
