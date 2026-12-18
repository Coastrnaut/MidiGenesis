// The one merge-and-promote action (MG-690, R6-068; extracted from MG-654). See merge_action.h.
#include "midigenesis/workspace/merge_action.h"

#include <cstdint>

#include "midigenesis/workspace/branch_switch.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/merge_conflicts.h"

namespace mg::ws {

Json mergeActionReport(const StagedMerge& s, const StagedPromotion* promotion, bool promote, bool acceptSemantic) {
    Json j = Json::object();
    j["operation"] = Json(std::string(promote ? "promote" : "merge"));
    j["applied"] = Json(false);
    Json target = Json::object();
    target["branch"] = Json(s.target.name);
    target["branch_id"] = Json(s.target.id.str());
    target["revision"] = Json(s.currentRevision.str());
    target["token"] = Json(s.currentToken);
    j["target"] = target;
    j["incoming_revision"] = Json(s.incomingRevision.str());
    j["ancestor_revision"] = Json(s.baseRevision.str());
    JsonArray taken;
    for (const auto& t : s.applied) taken.emplace_back(t);
    j["taken"] = Json(std::move(taken));
    JsonArray conflicts;
    for (const auto& cf : s.conflicts) {
        Json o = Json::object();
        o["kind"] = Json(std::string(mergeItemKindName(cf.kind)));
        o["identity"] = Json(cf.identity);
        o["reason"] = Json(cf.reason);
        conflicts.push_back(std::move(o));
    }
    j["conflicts"] = Json(std::move(conflicts));
    JsonArray ren;
    for (const auto& [from, to] : s.renumbered) {
        Json o = Json::object();
        o["from"] = Json(static_cast<std::int64_t>(from));
        o["to"] = Json(static_cast<std::int64_t>(to));
        ren.push_back(std::move(o));
    }
    j["renumbered"] = Json(std::move(ren));
    JsonArray left;  // MG-3563: song-wide parts of the other version that the merge does not bring
    for (const auto& l : s.leftOut) {
        Json o = Json::object();
        o["part"] = Json(l.part);
        o["reason"] = Json(l.reason);
        left.push_back(std::move(o));
    }
    j["left_out"] = Json(std::move(left));
    if (!promote) {  // MG-745
        JsonArray sem;
        for (const auto& f : semanticFindings(s)) sem.push_back(semanticFindingJson(f));
        j["semantic"] = Json(std::move(sem));
        j["accept_semantic"] = Json(acceptSemantic);
    }
    if (promotion) {
        Json cand = Json::object();
        cand["revision"] = Json(promotion->candidate.str());
        cand["hash"] = Json(promotion->candidateHash);
        cand["author"] = Json(promotion->author);
        j["candidate"] = cand;
    }
    return j;
}

MergeActionOutcome runMergeAction(WorkspaceService& svc, const MergeActionRequest& r) {
    MergeActionOutcome out;
    std::optional<StagedPromotion> promotion;
    StagedMerge staged;
    if (r.promote) {
        auto s = stagePromotion(svc, r.into, r.candidate, r.candidateHash);
        if (!s.ok()) {
            out.error = s.error();
            return out;
        }
        promotion = std::move(s).take();
        staged = promotion->merge;
    } else {
        auto s = stageMerge(svc, r.into, r.from, MergeScope{});
        if (!s.ok()) {
            out.error = s.error();
            return out;
        }
        staged = std::move(s).take();
    }
    out.report = mergeActionReport(staged, promotion ? &*promotion : nullptr, r.promote, r.acceptSemantic);
    if (!r.apply) return out;
    if (!staged.clean()) {
        out.error = Error{"ws.merge.conflicts", std::to_string(staged.conflicts.size()) +
                                                    " conflict(s) must be resolved in the studio before merging; nothing was written"};
        return out;
    }
    auto bridge = DocumentBridge::attach(svc, r.into);
    if (!bridge.ok()) {
        out.error = bridge.error();
        return out;
    }
    if (auto g = requireOrigin(bridge->head().branch, staged.target.id, staged.target.name); !g.ok()) {
        out.error = g.error();
        return out;
    }
    // The commit is prepared against the token the person reviewed: the service refuses it as stale when the target moved.
    staged.currentToken = r.baseToken;
    Result<CommitResult> committed = Error{"ws.merge.internal", "not committed"};
    if (promotion) {
        StagedPromotion p = *promotion;
        p.merge = staged;
        committed = commitPromotion(bridge.value(), p, r.label);
    } else {
        committed = commitMerge(bridge.value(), staged, r.label, MergeCommitOptions{r.acceptSemantic});
    }
    if (!committed.ok()) {
        out.error = committed.error();
        return out;
    }
    out.committed = committed.value();
    auto snap = svc.snapshotAt(committed->revision.str());
    if (!snap.ok()) {
        out.error = snap.error();
        return out;
    }
    Json result = Json::object();
    result["revision"] = Json(committed->revision.str());
    result["token"] = Json(committed->token.str());
    result["sequence"] = Json(static_cast<std::int64_t>(committed->sequence));
    result["envelope_hash"] = Json(snap->revision.envelopeHash);
    result["score_hash"] = Json(snap->revision.scoreHash);
    (*out.report)["result"] = result;
    (*out.report)["applied"] = Json(true);
    return out;
}

}  // namespace mg::ws
