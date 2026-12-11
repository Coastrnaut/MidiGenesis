// MG-1059 scoped proposal acceptance (see scoped_accept.h).
#include "midigenesis/workspace/scoped_accept.h"

#include "midigenesis/orchestration/state.h"

namespace mg::ws {

Result<ChangeRequest> scopedChangeRequest(const edit::ScopedProposal& proposal, std::string branch,
                                          const RevisionEnvelope& head, std::string reason) {
    ChangeRequest r;
    r.branch = std::move(branch);
    r.baseToken = proposal.baseToken;
    r.proposed = head;
    r.proposed.score = proposal.result;
    r.proposed.locks = orch::lockSummaryOf(r.proposed.score);
    r.kind = ChangeKind::ManualEdit;
    r.reason = std::move(reason);
    r.scope = edit::regenScopeText(proposal.scope);
    DeclaredScope s;
    s.tracks = proposal.scope.tracks;
    s.begin = proposal.scope.begin;
    s.end = proposal.scope.end;
    r.declaredScope = s;
    return r;
}

Result<CommitResult> acceptScopedProposal(WorkspaceService& service, const edit::ScopedProposal& proposal,
                                          std::string_view branch, const Actor& caller) {
    auto snap = service.snapshot(branch);
    if (!snap) return snap.error();
    std::string reason = proposal.report.log.empty() ? "scoped regeneration " + edit::regenScopeText(proposal.scope)
                                                     : proposal.report.log.front();
    if (reason.size() > 2000) reason.resize(2000);
    auto req = scopedChangeRequest(proposal, std::string(branch), snap.value().envelope, std::move(reason));
    if (!req) return req.error();
    auto res = service.commit(req.value(), caller);
    if (!res && res.error().code == "ws.service.stale")
        return Result<CommitResult>::fail(res.error().code, res.error().message + "; regenerate on the current version");
    return res;
}

Result<CommitResult> acceptFromSet(WorkspaceService& service, edit::ProposalSet& set, edit::ProposalId id,
                                   std::string_view branch, const Actor& caller) {
    using R = Result<CommitResult>;
    auto st = set.state(id);
    if (!st) return R::fail("regen.proposal_unknown", "no proposal " + std::to_string(id));
    if (*st == edit::ProposalState::Rejected)
        return R::fail("regen.proposal_rejected", "proposal " + std::to_string(id) + " was rejected; nothing was changed");
    if (*st != edit::ProposalState::Pending)
        return R::fail("ws.service.stale", "proposal " + std::to_string(id) + " is " + edit::proposalStateName(*st) +
                                               "; regenerate on the current version");
    auto res = acceptScopedProposal(service, *set.get(id), branch, caller);
    if (!res) return res;
    (void)set.markAccepted(id);
    return res;
}

}  // namespace mg::ws
