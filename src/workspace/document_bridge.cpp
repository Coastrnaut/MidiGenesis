// Document bridge (MG-327). See include/midigenesis/workspace/document_bridge.h and
// specs/327-mg-327-document-bridge/contracts/document-bridge.md.
#include "midigenesis/workspace/document_bridge.h"

#include <algorithm>

#include "midigenesis/workspace/branch_switch.h"

#include "midigenesis/orchestration/workbench.h"
#include "midigenesis/workspace/lock_rule.h"
#include "midigenesis/workspace/merge_numbers.h"
#include "midigenesis/workspace/plan_bridge.h"

namespace mg::ws {

namespace {

std::string bounded(std::string s, std::size_t max) {
    if (s.size() <= max) return s;
    s.resize(max);
    // Do not cut inside a UTF-8 sequence.
    while (!s.empty() && (static_cast<unsigned char>(s.back()) & 0xC0) == 0x80) s.pop_back();
    if (!s.empty() && (static_cast<unsigned char>(s.back()) & 0x80)) s.pop_back();
    return s;
}

// MG-379: the branch's durable undo state; a damaged undo record (ws.service.metadata) leaves undo unavailable instead of
// preventing the document from opening or saving.
Result<UndoState> readUndo(WorkspaceService& service, const std::string& branch) {
    auto st = service.undoState(branch);
    if (!st.ok() && st.error().code == "ws.service.metadata") return UndoState{};
    return st;
}

}  // namespace

ChangeKind gestureKind(const RevisionEnvelope& base, const Composition& edited) {
    return lockDelta(base.score, edited).changed() ? ChangeKind::LockChange : ChangeKind::ManualEdit;
}

Result<RevisionEnvelope> envelopeWithScore(const RevisionEnvelope& base, Composition score, std::string reason) {
    RevisionEnvelope e = base;
    e.locks = orch::lockSummaryOf(score);
    const bool musicChanged = !sameMusic(base.score, score);
    e.score = std::move(score);
    std::string why = bounded(std::move(reason), kMaxDetachReasonBytes);
    if (why.empty()) why = "manual edit";
    if (e.planState == PlanState::Attached && musicChanged) {
        // MG-328: the plan no longer describes the music. Keep it as a reference, never recompile, and remove the
        // score's plan mirror so no plan-driven path can rebuild music from it.
        e.planState = PlanState::Detached;
        e.detachReason = why;
        e.score.metadata.erase(kPlanMirrorKey);
    } else if (e.planState == PlanState::Detached) {
        e.score.metadata.erase(kPlanMirrorKey);
    } else if (e.planState == PlanState::None && musicChanged && e.score.metadata.count(kPlanMirrorKey)) {
        // A plan carried by imported material (v1 .mgproj, workbench metadata) was never compiled in this workspace:
        // keep its text as a detached reference and remove the mirror.
        auto st = orch::wb::planState(e.score);
        if (st.project) {
            e.plan = st.project->plan;
            e.planState = PlanState::Detached;
            e.detachReason = bounded(why + " (plan imported with the score, not compiled in this workspace)", kMaxDetachReasonBytes);
            e.score.metadata.erase(kPlanMirrorKey);
        }
    }
    if (auto v = validateEnvelope(e); !v.ok()) return v.error();
    return e;
}

Result<DocumentBridge> DocumentBridge::attach(WorkspaceService& service, std::string branch) {
    auto snap = service.snapshot(branch);
    if (!snap.ok()) return snap.error();
    auto undo = readUndo(service, branch);
    if (!undo.ok()) return undo.error();
    return DocumentBridge(service, std::move(branch), std::move(snap).take(), std::move(undo).take());
}

Result<DocumentBridge> DocumentBridge::attachNewestIntact(WorkspaceService& service, std::string branch, std::string* shownRevision) {
    if (!service.readOnly())
        return Result<DocumentBridge>::fail("ws.bridge.read_only_only", "an earlier version is shown in place of the newest only in a read-only open");
    auto head = attach(service, branch);
    if (head.ok()) return head;
    const Error headError = head.error();
    if (headError.code.rfind("ws.blob.", 0) != 0 && headError.code.rfind("ws.envelope.", 0) != 0) return headError;
    auto versions = service.history(branch, 1000);  // newest first along first parents
    if (!versions.ok()) return versions.error();
    auto undo = readUndo(service, branch);
    for (const auto& v : versions.value()) {
        auto snap = service.snapshotAt(v.record.id.str());
        if (!snap.ok()) continue;  // this version's content is damaged too
        if (shownRevision) *shownRevision = v.record.id.str();
        return DocumentBridge(service, std::move(branch), std::move(snap).take(), undo.ok() ? std::move(undo).take() : UndoState{});
    }
    return Result<DocumentBridge>::fail(headError.code, "no version among the newest 1000 reads intact: " + headError.message);
}

Status DocumentBridge::reload() {
    auto snap = service_->snapshot(branch_);
    if (!snap.ok()) return snap.error();  // committed, but the head could not be re-read
    auto undo = readUndo(*service_, branch_);
    if (!undo.ok()) return undo.error();
    head_ = std::move(snap).take();
    undoState_ = std::move(undo).take();
    lastError_.reset();
    return okStatus();
}

Result<CommitResult> DocumentBridge::finish(Result<CommitResult> r) {
    if (!r.ok()) return refuse<CommitResult>(r.error());
    if (auto st = reload(); !st.ok()) return refuse<CommitResult>(st.error());
    return r;
}

Result<CommitResult> DocumentBridge::submit(RevisionEnvelope proposed, ChangeKind kind, std::string baseToken, std::string label,
                                            const std::optional<ProviderRef>& provider, const TransactionHook& alsoInTransaction,
                                            const std::optional<RevisionId>& draftSource) {
    ChangeRequest req;
    req.baseToken = std::move(baseToken);
    req.proposed = std::move(proposed);
    req.kind = kind;
    req.reason = std::move(label);
    req.provider = provider;
    req.alsoInTransaction = alsoInTransaction;  // MG-561 (empty unless the caller stores more with the version)
    req.draftSource = draftSource;              // MG-4147: the draft an approval accepts
    return submitRequest(std::move(req));
}

Result<CommitResult> DocumentBridge::submitRequest(ChangeRequest req) {
    req.branch = branch_;
    req.reason = bounded(std::move(req.reason), kMaxReasonBytes);
    auto r = service_->commit(req, Actor::user());
    if (!r.ok() && r.error().code == "ws.service.noop") return refuse<CommitResult>(Error{"ws.bridge.noop", "nothing changed"});
    return finish(std::move(r));
}

Result<CommitResult> DocumentBridge::edit(Composition edited, std::string label) {
    const ChangeKind kind = gestureKind(head_.envelope, edited);
    auto env = envelopeWithScore(head_.envelope, std::move(edited), "manual edit: " + label);
    if (!env.ok()) return refuse<CommitResult>(env.error());
    ChangeRequest req;
    req.baseToken = token();
    req.proposed = std::move(env).take();
    req.kind = kind;
    req.reason = std::move(label);
    req.listeningAids = listeningAids_;
    return submitRequest(std::move(req));
}

Result<std::vector<CommitResult>> DocumentBridge::editSequence(const std::vector<GestureStep>& steps) {
    using V = std::vector<CommitResult>;
    if (steps.empty()) return refuse<V>(Error{"ws.bridge.noop", "nothing changed"});
    std::vector<ChangeRequest> reqs;
    reqs.reserve(steps.size());  // no reallocation: `prev` points into it
    const RevisionEnvelope* prev = &head_.envelope;
    for (const auto& s : steps) {
        if (!s.score) return refuse<V>(Error{"ws.bridge.empty", "a pending edit holds no song"});
        ChangeRequest req;
        req.kind = gestureKind(*prev, *s.score);
        auto env = envelopeWithScore(*prev, *s.score, "manual edit: " + s.label);
        if (!env.ok()) return refuse<V>(env.error());
        req.proposed = std::move(env).take();
        req.baseToken = reqs.empty() ? token() : std::string();  // later steps: the version written before them
        req.branch = branch_;
        req.reason = bounded(s.label, kMaxReasonBytes);
        req.listeningAids = listeningAids_;
        reqs.push_back(std::move(req));
        prev = &reqs.back().proposed;
    }
    auto r = service_->commitSequence(std::move(reqs), Actor::user());
    if (!r.ok() && r.error().code == "ws.service.noop") return refuse<V>(Error{"ws.bridge.noop", "nothing changed"});
    if (!r.ok()) return refuse<V>(r.error());
    if (auto st = reload(); !st.ok()) return refuse<V>(st.error());
    return r;
}

Result<CommitResult> DocumentBridge::approve(Composition proposed, std::string_view baseToken, std::string label,
                                             const std::optional<BranchId>& origin, const std::optional<ProviderRef>& provider,
                                             const std::optional<RevisionId>& draftSource) {
    if (auto g = requireOrigin(head_.branch, origin); !g.ok()) return refuse<CommitResult>(g.error());  // MG-382
    if (baseToken.empty() || !RevisionToken::parse(baseToken).ok())
        return refuse<CommitResult>(Error{"ws.bridge.token", "the proposal has no valid base revision token"});
    auto env = envelopeWithScore(head_.envelope, std::move(proposed), "approved: " + label);
    if (!env.ok()) return refuse<CommitResult>(env.error());
    return submit(std::move(env).take(), ChangeKind::Approval, std::string(baseToken), std::move(label), provider, {}, draftSource);
}

Result<CommitResult> DocumentBridge::commitEnvelope(RevisionEnvelope proposed, ChangeKind kind, std::string_view baseToken, std::string label,
                                                    const std::optional<BranchId>& origin, const std::optional<ProviderRef>& provider,
                                                    const TransactionHook& alsoInTransaction, const std::optional<RevisionId>& draftSource) {
    if (auto g = requireOrigin(head_.branch, origin); !g.ok()) return refuse<CommitResult>(g.error());  // MG-382
    if (baseToken.empty() || !RevisionToken::parse(baseToken).ok())
        return refuse<CommitResult>(Error{"ws.bridge.token", "the change has no valid base revision token"});
    return submit(std::move(proposed), kind, std::string(baseToken), std::move(label), provider, alsoInTransaction, draftSource);
}

Result<CommitResult> DocumentBridge::commitCompiled(RevisionEnvelope proposed, std::string_view baseToken, std::string label,
                                                    const std::optional<PlanOrigin>& planOrigin,
                                                    const std::optional<CompileRecall>& recall, bool personAccepts) {
    if (baseToken.empty() || !RevisionToken::parse(baseToken).ok())
        return refuse<CommitResult>(Error{"ws.bridge.token", "the change has no valid base revision token"});
    ChangeRequest req;
    req.baseToken = std::string(baseToken);
    req.proposed = std::move(proposed);
    req.kind = ChangeKind::MglCompile;
    req.reason = std::move(label);
    req.planOrigin = planOrigin;  // MG-1236
    req.recall = recall;          // MG-3053
    req.personAccepts = personAccepts;  // MG-4378
    return submitRequest(std::move(req));
}

Result<CommitResult> DocumentBridge::merge(RevisionEnvelope merged, std::string_view baseToken, std::vector<RevisionId> parents,
                                           std::string label, const std::optional<BranchId>& origin, std::string scope,
                                           const std::optional<std::string>& promoteRationale, const TransactionHook& alsoInTransaction) {
    if (auto g = requireOrigin(head_.branch, origin); !g.ok()) return refuse<CommitResult>(g.error());  // MG-382
    if (baseToken.empty() || !RevisionToken::parse(baseToken).ok())
        return refuse<CommitResult>(Error{"ws.bridge.token", "the merge has no valid base revision token"});
    ChangeRequest req;
    req.baseToken = std::string(baseToken);
    req.proposed = std::move(merged);
    req.kind = ChangeKind::Merge;
    req.mergeParents = std::move(parents);
    req.reason = label;
    req.scope = bounded(scope.empty() ? std::string("merge") : std::move(scope), kMaxScopeBytes);
    req.decision = DecisionInput{DecisionKind::Merge, std::nullopt, bounded(std::move(label), kMaxReasonBytes)};
    if (promoteRationale) req.decision = DecisionInput{DecisionKind::Promote, std::nullopt, bounded(*promoteRationale, kMaxReasonBytes)};  // MG-4704
    req.alsoInTransaction = alsoInTransaction;
    return submitRequest(std::move(req));
}

std::size_t DocumentBridge::partialMergeRoom(const RevisionId& incoming, const std::string& label) {
    // The decision needs the most beside `what`: "partial merge of <version> (<what>): <label>". Of a long label the first
    // 200 bytes are counted; the rest of it is what the decision's limit cuts.
    constexpr std::size_t kLabelBytes = 200;
    const std::size_t beside = ("partial merge of " + incoming.str() + " (): ").size() + std::min(label.size(), kLabelBytes);
    return std::min(kMaxReasonBytes, kMaxScopeBytes) - beside;
}

Result<CommitResult> DocumentBridge::partialMerge(RevisionEnvelope merged, std::string_view baseToken, const RevisionId& incoming,
                                                  const std::string& what, std::string label, const std::optional<BranchId>& origin,
                                                  const std::optional<std::string>& promoteRationale, const TransactionHook& alsoInTransaction) {
    if (auto g = requireOrigin(head_.branch, origin); !g.ok()) return refuse<CommitResult>(g.error());  // MG-382
    if (baseToken.empty() || !RevisionToken::parse(baseToken).ok())
        return refuse<CommitResult>(Error{"ws.bridge.token", "the merge has no valid base revision token"});
    ChangeRequest req;
    req.baseToken = std::string(baseToken);
    req.proposed = std::move(merged);
    req.kind = ChangeKind::Approval;  // MG-4263: one parent; the other version is not merged as a whole (MG-508)
    req.reason = label;
    req.scope = bounded(std::string(kPartialMergeScope) + incoming.str() + " " + what, kMaxScopeBytes);
    req.decision = DecisionInput{DecisionKind::Merge, std::nullopt,
                                 bounded("partial merge of " + incoming.str() + " (" + what + "): " + label, kMaxReasonBytes)};
    if (promoteRationale) {  // MG-4704: a partial promotion of a draft; the draft head is still checked for a rejected candidate
        req.decision = DecisionInput{DecisionKind::Promote, std::nullopt, bounded(*promoteRationale, kMaxReasonBytes)};
        req.promotedFrom = incoming;
    }
    req.alsoInTransaction = alsoInTransaction;
    return submitRequest(std::move(req));
}

Result<CommitResult> DocumentBridge::promote(RevisionEnvelope merged, std::string_view baseToken, const RevisionId& candidate,
                                             const std::string& candidateHash, std::string label, const std::optional<BranchId>& origin,
                                             const std::optional<ProviderRef>& provider) {
    if (auto g = requireOrigin(head_.branch, origin); !g.ok()) return refuse<CommitResult>(g.error());  // MG-382
    if (baseToken.empty() || !RevisionToken::parse(baseToken).ok())
        return refuse<CommitResult>(Error{"ws.bridge.token", "the promotion has no valid base revision token"});
    ChangeRequest req;
    req.baseToken = std::string(baseToken);
    req.proposed = std::move(merged);
    req.kind = ChangeKind::Merge;
    req.mergeParents = {candidate};
    req.reason = label;
    req.scope = "promote " + candidate.str();
    req.provider = provider;  // MG-2547: the candidate's model credit
    req.decision = DecisionInput{DecisionKind::Promote, std::nullopt,
                                 bounded("candidate " + candidate.str() + " " + candidateHash + ": " + label, kMaxReasonBytes)};
    return submitRequest(std::move(req));
}

Result<CommitResult> DocumentBridge::acceptPartial(RevisionEnvelope proposed, std::string_view baseToken, const RevisionId& candidate,
                                                   const std::string& candidateHash, const std::string& selection, std::string label,
                                                   const std::optional<BranchId>& origin, const std::optional<ProviderRef>& provider) {
    if (auto g = requireOrigin(head_.branch, origin); !g.ok()) return refuse<CommitResult>(g.error());  // MG-382
    if (baseToken.empty() || !RevisionToken::parse(baseToken).ok())
        return refuse<CommitResult>(Error{"ws.bridge.token", "the partial acceptance has no valid base revision token"});
    ChangeRequest req;
    req.baseToken = std::string(baseToken);
    req.proposed = std::move(proposed);
    req.kind = ChangeKind::Approval;  // one parent: the candidate is not merged as a whole (MG-508)
    req.reason = label;
    req.scope = bounded("partial " + candidate.str() + " " + selection, kMaxScopeBytes);
    req.provider = provider;
    req.draftSource = candidate;  // MG-4147: the draft this part was taken from (MG-2887)
    req.decision = DecisionInput{DecisionKind::Approve, std::nullopt,
                                 bounded("partial candidate " + candidate.str() + " " + candidateHash + " (" + selection + "): " + label,
                                         kMaxReasonBytes)};
    return submitRequest(std::move(req));
}

Result<CommitResult> DocumentBridge::acceptCombined(RevisionEnvelope proposed, std::string_view baseToken, const std::vector<PartRecord>& parts,
                                                    std::string label, const std::optional<BranchId>& origin,
                                                    const std::optional<ProviderRef>& provider) {
    if (auto g = requireOrigin(head_.branch, origin); !g.ok()) return refuse<CommitResult>(g.error());  // MG-382
    if (baseToken.empty() || !RevisionToken::parse(baseToken).ok())
        return refuse<CommitResult>(Error{"ws.bridge.token", "the combined acceptance has no valid base revision token"});
    std::string rationale = "combined partial:";
    std::string scope = "combined partial";
    for (std::size_t i = 0; i < parts.size(); ++i) {
        rationale += (i ? "; " : " ") + parts[i].candidate.str() + " " + parts[i].candidateHash + " (" + parts[i].selection + ")";
        scope += " " + parts[i].candidate.str();
    }
    rationale += ": " + label;
    if (rationale.size() > kMaxReasonBytes)  // MG-3359 FR-003: refused, never shortened
        return refuse<CommitResult>(Error{"cand.combined.too_long", "the record of this combined acceptance would be longer than " +
                                                                        std::to_string(kMaxReasonBytes) + " bytes; accept fewer parts at once"});
    ChangeRequest req;
    req.baseToken = std::string(baseToken);
    req.proposed = std::move(proposed);
    req.kind = ChangeKind::Approval;  // one parent: no candidate is merged as a whole (MG-508)
    req.reason = std::move(label);
    req.scope = bounded(std::move(scope), kMaxScopeBytes);
    req.provider = provider;
    req.decision = DecisionInput{DecisionKind::Approve, std::nullopt, std::move(rationale)};
    return submitRequest(std::move(req));
}

Result<CommitResult> DocumentBridge::restoreTo(const Snapshot& target, std::string label) {
    ChangeRequest req;
    req.baseToken = token();
    req.proposed = target.envelope;
    req.kind = ChangeKind::Restore;
    req.restoreTarget = target.revision.id;
    req.scope = "restore " + target.revision.id.str();
    req.reason = label;
    req.listeningAids = listeningAids_;
    req.decision = DecisionInput{DecisionKind::Restore, std::nullopt, bounded(std::move(label), kMaxReasonBytes)};
    return submitRequest(std::move(req));
}

Result<CommitResult> DocumentBridge::undo() {
    if (!undoState_.undoTarget) return refuse<CommitResult>(Error{"ws.bridge.empty", "nothing to undo"});
    auto r = service_->restore(branch_, token(), undoState_.undoTarget->str(), ChangeKind::Undo, "undo", Actor::user(), listeningAids_);
    return finish(std::move(r));
}

Result<CommitResult> DocumentBridge::redo() {
    if (!undoState_.redoTarget) return refuse<CommitResult>(Error{"ws.bridge.empty", "nothing to redo"});
    auto r = service_->restore(branch_, token(), undoState_.redoTarget->str(), ChangeKind::Redo, "redo", Actor::user(), listeningAids_);
    return finish(std::move(r));
}

Result<bool> DocumentBridge::refresh() {
    auto snap = service_->snapshot(branch_);
    if (!snap.ok()) return refuse<bool>(snap.error());
    auto undo = readUndo(*service_, branch_);
    if (!undo.ok()) return refuse<bool>(undo.error());
    const bool changed = !(snap->token == head_.token);
    head_ = std::move(snap).take();
    undoState_ = std::move(undo).take();
    return changed;
}

Status DocumentBridge::adoptHead(Snapshot head, UndoState undo) {
    if (!(head.branch.id == head_.branch.id)) return Status::fail("ws.bridge.branch", "the stored version belongs to another branch");
    if (head.token.sequence <= head_.token.sequence)
        return Status::fail("ws.bridge.adopt", "the stored version is not newer than the version shown");
    head_ = std::move(head);
    undoState_ = std::move(undo);
    lastError_.reset();
    return okStatus();
}

}  // namespace mg::ws
