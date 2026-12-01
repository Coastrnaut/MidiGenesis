// Document bridge (MG-327). See include/midigenesis/workspace/document_bridge.h and
// specs/327-mg-327-document-bridge/contracts/document-bridge.md.
#include "midigenesis/workspace/document_bridge.h"

#include <set>

#include "midigenesis/orchestration/workbench.h"
#include "midigenesis/workspace/plan_bridge.h"

namespace mg::ws {

namespace {

std::set<std::string> lockKeys(const orch::LockSummary& l) {
    std::set<std::string> out;
    for (const auto& t : l.tracks) out.insert("track:" + t);
    for (auto n : l.notes) out.insert("note:" + std::to_string(n));
    for (auto c : l.chords) out.insert("chord:" + std::to_string(c));
    for (const auto& s : l.sections) out.insert("section:" + s);
    for (const auto& r : l.regions) out.insert("region:" + r);  // MG-443
    return out;
}

std::string bounded(std::string s, std::size_t max) {
    if (s.size() <= max) return s;
    s.resize(max);
    // Do not cut inside a UTF-8 sequence.
    while (!s.empty() && (static_cast<unsigned char>(s.back()) & 0xC0) == 0x80) s.pop_back();
    if (!s.empty() && (static_cast<unsigned char>(s.back()) & 0x80)) s.pop_back();
    return s;
}

}  // namespace

ChangeKind gestureKind(const RevisionEnvelope& base, const Composition& edited) {
    return lockKeys(base.locks) == lockKeys(orch::lockSummaryOf(edited)) ? ChangeKind::ManualEdit : ChangeKind::LockChange;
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
    return DocumentBridge(service, std::move(branch), std::move(snap).take());
}

Result<CommitResult> DocumentBridge::finish(Result<CommitResult> r, const RevisionId& previous, bool pushUndo, bool clearRedo) {
    if (!r.ok()) return refuse<CommitResult>(r.error());
    auto snap = service_->snapshot(branch_);
    if (!snap.ok()) return refuse<CommitResult>(snap.error());  // committed, but the head could not be re-read
    head_ = std::move(snap).take();
    if (pushUndo) {
        undo_.push_back(previous);
        if (undo_.size() > kMaxBridgeUndo) undo_.erase(undo_.begin());
    }
    if (clearRedo) redo_.clear();
    lastError_.reset();
    return r;
}

Result<CommitResult> DocumentBridge::submit(RevisionEnvelope proposed, ChangeKind kind, std::string baseToken, std::string label,
                                            bool clearRedo) {
    ChangeRequest req;
    req.branch = branch_;
    req.baseToken = std::move(baseToken);
    req.proposed = std::move(proposed);
    req.kind = kind;
    req.reason = bounded(std::move(label), kMaxReasonBytes);
    const RevisionId previous = head_.revision.id;
    auto r = service_->commit(req, Actor::user());
    if (!r.ok() && r.error().code == "ws.service.noop") return refuse<CommitResult>(Error{"ws.bridge.noop", "nothing changed"});
    return finish(std::move(r), previous, true, clearRedo);
}

Result<CommitResult> DocumentBridge::edit(Composition edited, std::string label) {
    const ChangeKind kind = gestureKind(head_.envelope, edited);
    auto env = envelopeWithScore(head_.envelope, std::move(edited), "manual edit: " + label);
    if (!env.ok()) return refuse<CommitResult>(env.error());
    return submit(std::move(env).take(), kind, token(), std::move(label), true);
}

Result<CommitResult> DocumentBridge::approve(Composition proposed, std::string_view baseToken, std::string label) {
    if (baseToken.empty() || !RevisionToken::parse(baseToken).ok())
        return refuse<CommitResult>(Error{"ws.bridge.token", "the proposal has no valid base revision token"});
    auto env = envelopeWithScore(head_.envelope, std::move(proposed), "approved: " + label);
    if (!env.ok()) return refuse<CommitResult>(env.error());
    return submit(std::move(env).take(), ChangeKind::Approval, std::string(baseToken), std::move(label), true);
}

Result<CommitResult> DocumentBridge::commitEnvelope(RevisionEnvelope proposed, ChangeKind kind, std::string_view baseToken, std::string label) {
    if (baseToken.empty() || !RevisionToken::parse(baseToken).ok())
        return refuse<CommitResult>(Error{"ws.bridge.token", "the change has no valid base revision token"});
    return submit(std::move(proposed), kind, std::string(baseToken), std::move(label), true);
}

Result<CommitResult> DocumentBridge::undo() {
    if (undo_.empty()) return refuse<CommitResult>(Error{"ws.bridge.empty", "nothing to undo"});
    const RevisionId target = undo_.back();
    const RevisionId current = head_.revision.id;
    auto r = service_->restore(branch_, token(), target.str(), ChangeKind::Undo, "undo", Actor::user());
    auto out = finish(std::move(r), current, false, false);
    if (out.ok()) {
        undo_.pop_back();
        redo_.push_back(current);
    }
    return out;
}

Result<CommitResult> DocumentBridge::redo() {
    if (redo_.empty()) return refuse<CommitResult>(Error{"ws.bridge.empty", "nothing to redo"});
    const RevisionId target = redo_.back();
    const RevisionId current = head_.revision.id;
    auto r = service_->restore(branch_, token(), target.str(), ChangeKind::Redo, "redo", Actor::user());
    auto out = finish(std::move(r), current, false, false);
    if (out.ok()) {
        redo_.pop_back();
        undo_.push_back(current);
    }
    return out;
}

Result<bool> DocumentBridge::refresh() {
    auto snap = service_->snapshot(branch_);
    if (!snap.ok()) return refuse<bool>(snap.error());
    const bool changed = !(snap->token == head_.token);
    head_ = std::move(snap).take();
    if (changed) {  // another writer committed: the session's undo/redo lists no longer describe a linear history
        undo_.clear();
        redo_.clear();
    }
    return changed;
}

}  // namespace mg::ws
