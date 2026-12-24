// Candidate promotion (MG-388). Contract: specs/388-mg-388-candidate-promotion/contracts/candidate-promotion.md.
#include "midigenesis/workspace/candidate_promotion.h"

#include <algorithm>
#include <map>
#include <set>
#include <string>

#include "midigenesis/workspace/merge_numbers.h"
#include "midigenesis/workspace/storage_budget.h"

namespace mg::ws {

Result<std::vector<CandidateVersion>> listCandidateVersions(WorkspaceService& service) {
    auto branches = service.branches();
    if (!branches.ok()) return branches.error();
    std::vector<CandidateVersion> out;
    for (const auto& b : branches.value()) {
        if (b.kind == BranchKind::Main || b.archived || !b.head) continue;
        auto snap = service.snapshotAt(b.head->str());
        if (!snap.ok()) return snap.error();
        const RevisionRecord& r = snap->revision;
        if (r.author.rfind("agent:", 0) != 0) continue;
        // Only the version recorded on this branch is its candidate (a fresh alternative of a candidate is not one).
        if (r.branch != b.id) continue;
        CandidateVersion c{r.id, r.sequence, b.name, r.envelopeHash, r.author.substr(6), std::nullopt, r.reason};
        if (auto meta = service.revisionMetadata(r.id.str()); meta.ok()) c.provider = meta->provider;
        out.push_back(std::move(c));
    }
    std::sort(out.begin(), out.end(), [](const CandidateVersion& a, const CandidateVersion& b) { return a.sequence > b.sequence; });
    return out;
}

Result<Snapshot> verifyCandidate(WorkspaceService& service, std::string_view candidate, std::string_view candidateHash) {
    using R = Result<Snapshot>;
    if (candidate.substr(0, 4) != "rev_") return R::fail("ws.service.revision", "a candidate is named by its version id");
    auto snap = service.snapshotAt(candidate);  // verified content
    if (!snap.ok()) return snap.error();
    if (snap->revision.author.rfind("agent:", 0) != 0)
        return R::fail("ws.promote.candidate", "version " + snap->revision.id.str() + " was not proposed by an assistant");
    if (snap->revision.envelopeHash != candidateHash)
        return R::fail("ws.promote.hash", "version " + snap->revision.id.str() + " does not have the content that was chosen");
    return snap;
}

namespace {

// MG-1240: the candidate with only the notes this merge takes from it, so that tracks and regions left out of the
// merge are not reported. It has the numbers of the merged song (MG-3559).
Composition mergedPartOf(const StagedMerge& merge) {
    const std::set<std::string> applied(merge.applied.begin(), merge.applied.end());
    Composition out = merge.incoming.score;
    for (auto& t : out.tracks)
        std::erase_if(t.notes, [&](const Note& n) { return !applied.count("note:" + std::to_string(n.id)); });
    return out;
}

}  // namespace

Result<StagedPromotion> stagePromotion(WorkspaceService& service, std::string_view target, std::string_view candidate,
                                       std::string_view candidateHash, const MergeScope& scope,
                                       const PromotionStageOptions& options) {
    auto snap = verifyCandidate(service, candidate, candidateHash);
    if (!snap.ok()) return snap.error();
    {  // MG-2011: no merge is offered for a rejected candidate (verifyCandidate itself stays unguarded: rejecting,
       // reinstating and keeping as an alternative select candidates through it).
        auto rd = service.store().read();
        if (!rd.ok()) return rd.error();
        if (auto st = refuseRejectedCandidate(*rd.value(), snap->revision.id); !st.ok()) return st.error();
    }
    auto merge = stageMerge(service, target, snap->revision.id.str(), scope);
    if (!merge.ok()) return merge.error();
    StagedPromotion out{snap->revision.id, snap->revision.envelopeHash, snap->revision.author, std::nullopt, std::move(merge).take()};
    if (options.checkHarmony)  // MG-1240
        out.interference = harmonicInterference(out.merge.base.score, out.merge.current.score, mergedPartOf(out.merge));
    if (auto meta = service.revisionMetadata(snap->revision.id.str()); meta.ok()) out.provider = meta->provider;
    return out;
}

Result<CommitResult> commitPromotion(DocumentBridge& person, const StagedPromotion& staged, std::string label) {
    if (!staged.merge.clean())
        return Error{"ws.merge.conflicts", std::to_string(staged.merge.conflicts.size()) + " conflict(s) must be resolved before accepting"};
    if (staged.merge.partial()) {
        // MG-4263: a promotion limited to tracks or bars that leaves part of the candidate behind is recorded with one
        // parent, as a limited merge, so the rest stays mergeable; the song remembers the candidate (MG-3559).
        // MG-2011: this limited acceptance is no Promote merge, so the service does not check the candidate's disposition;
        // it is checked here, just before the save (a read-only workspace keeps its own refusal).
        if (!person.readOnly()) {
            auto rd = person.service().store().read();
            if (!rd.ok()) return rd.error();
            if (auto st = refuseRejectedCandidate(*rd.value(), staged.candidate); !st.ok()) return st.error();
        }
        RevisionEnvelope proposed = staged.merge.proposed;
        rememberMerge(proposed.score, staged.merge);
        return person.partialMerge(std::move(proposed), staged.merge.currentToken, staged.candidate,
                                   partialScopeText(staged.merge.scope) + "; promotion of " + staged.candidateHash, std::move(label), staged.merge.target.id);
    }
    RevisionEnvelope proposed = staged.merge.proposed;
    rememberMerge(proposed.score, staged.merge);
    return person.promote(std::move(proposed), staged.merge.currentToken, staged.candidate, staged.candidateHash, std::move(label),
                          staged.merge.target.id, staged.provider);  // MG-2547: the promoted version keeps the model credit
}

}  // namespace mg::ws
