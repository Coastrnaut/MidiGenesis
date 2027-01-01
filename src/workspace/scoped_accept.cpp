// MG-1059 scoped proposal acceptance (see scoped_accept.h).
#include "midigenesis/workspace/scoped_accept.h"

#include <algorithm>
#include <functional>
#include <set>

#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/scope_check.h"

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
    s.earlyNotes = proposal.earlyNotes;  // MG-5404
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

// ---- MG-3022: report of a scoped edit (returned, never stored) ----

namespace {

std::vector<StableId> sorted(std::vector<StableId> ids) {
    std::sort(ids.begin(), ids.end());
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
    return ids;
}

std::set<StableId> noteIdsOf(const Composition& c) {
    std::set<StableId> out;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) out.insert(n.id);
    return out;
}

// intended (added, removed, altered) and outside, from the proposal itself.
void fillIntended(ScopedEditReport& r, const edit::ScopedProposal& p) {
    DeclaredScope s;
    s.tracks = p.scope.tracks;
    s.begin = p.scope.begin;
    s.end = p.scope.end;
    s.earlyNotes = p.earlyNotes;
    r.outside = sorted(outOfScopeNoteIds(p.base, p.result, s));
    const std::set<StableId> outside(r.outside.begin(), r.outside.end());
    const auto inBase = noteIdsOf(p.base), inResult = noteIdsOf(p.result);
    for (const StableId id : sorted(changedNoteIds(p.base, p.result))) {
        if (outside.count(id)) continue;
        if (!inBase.count(id)) r.added.push_back(id);
        else if (!inResult.count(id)) r.removed.push_back(id);
        else r.altered.push_back(id);
    }
}

// Reads the head before and after the one attempt and describes the outcome.
ScopedEditReport reportAround(WorkspaceService& service, std::string_view branch, const edit::ScopedProposal* proposal,
                              const std::function<Result<CommitResult>()>& attempt) {
    ScopedEditReport r;
    if (proposal) fillIntended(r, *proposal);
    auto before = service.snapshot(branch);
    if (before) {
        r.beforeRevision = before.value().revision.id;
        r.beforeHash = before.value().revision.envelopeHash;
    }
    auto res = attempt();
    auto after = service.snapshot(branch);
    if (after) {
        r.afterRevision = after.value().revision.id;
        r.afterHash = after.value().revision.envelopeHash;
    }
    if (res) {
        r.committed = true;
        r.result = res.value();
        if (before && after) r.actual = sorted(changedNoteIds(before.value().envelope.score, after.value().envelope.score));
        std::vector<StableId> intended = r.added;
        intended.insert(intended.end(), r.removed.begin(), r.removed.end());
        intended.insert(intended.end(), r.altered.begin(), r.altered.end());
        r.agree = before && after && sorted(std::move(intended)) == r.actual;
        return r;
    }
    r.refusal = res.error();
    if (before && after) r.priorKept = r.beforeRevision == r.afterRevision && r.beforeHash == r.afterHash;
    return r;
}

Json idArray(const std::vector<StableId>& ids) {
    Json a = Json::array();
    for (const StableId id : ids) a.push(Json(static_cast<std::uint64_t>(id)));
    return a;
}

Json head(const std::string& hash, const RevisionId& id) {
    if (hash.empty()) return Json(nullptr);
    Json h = Json::object();
    h["revision"] = Json(id.str());
    h["hash"] = Json(hash);
    return h;
}

}  // namespace

std::string ScopedEditReport::text() const {
    std::string t = committed ? "committed" : "refused";
    if (refusal) t += ": " + refusal->code + ": " + refusal->message;
    t += "\nintended added: " + describeNoteIds(added);
    t += "\nintended removed: " + describeNoteIds(removed);
    t += "\nintended altered: " + describeNoteIds(altered);
    t += "\noutside the scope: " + describeNoteIds(outside);
    t += "\nactual: " + describeNoteIds(actual);
    if (committed) t += std::string("\nintended and actual agree: ") + (agree ? "yes" : "no");
    if (!committed)
        t += std::string("\nprior score kept: ") + (!priorKept ? "could not be checked" : (*priorKept ? "yes" : "no"));
    return t;
}

ScopedEditReport acceptScopedProposalReported(WorkspaceService& service, const edit::ScopedProposal& proposal,
                                              std::string_view branch, const Actor& caller) {
    return reportAround(service, branch, &proposal,
                        [&] { return acceptScopedProposal(service, proposal, branch, caller); });
}

ScopedEditReport acceptFromSetReported(WorkspaceService& service, edit::ProposalSet& set, edit::ProposalId id,
                                       std::string_view branch, const Actor& caller) {
    std::optional<edit::ScopedProposal> proposal;
    if (const auto* p = set.get(id)) proposal = *p;
    return reportAround(service, branch, proposal ? &*proposal : nullptr,
                        [&] { return acceptFromSet(service, set, id, branch, caller); });
}

ScopedEditReport reportScopedAttempt(WorkspaceService& service, const edit::ScopedProposal& proposal, std::string_view branch,
                                     const std::function<Result<CommitResult>()>& attempt) {
    return reportAround(service, branch, &proposal, attempt);
}

Json scopedEditReportJson(const ScopedEditReport& r) {
    Json j = Json::object();
    j["schema"] = Json("mg.ws.scoped_edit_report/1");
    j["committed"] = Json(r.committed);
    j["revision"] = r.result ? Json(r.result->revision.str()) : Json(nullptr);
    if (r.refusal) {
        Json e = Json::object();
        e["code"] = Json(r.refusal->code);
        e["message"] = Json(r.refusal->message);
        j["refusal"] = e;
    } else {
        j["refusal"] = Json(nullptr);
    }
    Json intended = Json::object();
    intended["added"] = idArray(r.added);
    intended["removed"] = idArray(r.removed);
    intended["altered"] = idArray(r.altered);
    j["intended"] = intended;
    j["outside"] = idArray(r.outside);
    j["actual"] = idArray(r.actual);
    j["agree"] = Json(r.agree);
    j["before"] = head(r.beforeHash, r.beforeRevision);
    j["after"] = head(r.afterHash, r.afterRevision);
    if (r.priorKept) j["prior_kept"] = Json(*r.priorKept);
    return j;
}

}  // namespace mg::ws
