// Candidate promotion (MG-388). Contract: specs/388-mg-388-candidate-promotion/contracts/candidate-promotion.md.
#include "midigenesis/workspace/candidate_promotion.h"

#include <algorithm>
#include <map>
#include <set>
#include <string>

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
// merge are not reported.
Composition mergedPartOf(const Composition& candidate, const StagedMerge& merge) {
    const std::set<std::string> applied(merge.applied.begin(), merge.applied.end());
    const std::map<StableId, StableId> renumbered(merge.renumbered.begin(), merge.renumbered.end());
    Composition out = candidate;
    for (auto& t : out.tracks)
        std::erase_if(t.notes, [&](const Note& n) {
            const auto it = renumbered.find(n.id);
            return !applied.count("note:" + std::to_string(it == renumbered.end() ? n.id : it->second));
        });
    return out;
}

}  // namespace

Result<StagedPromotion> stagePromotion(WorkspaceService& service, std::string_view target, std::string_view candidate,
                                       std::string_view candidateHash, const MergeScope& scope,
                                       const PromotionStageOptions& options) {
    auto snap = verifyCandidate(service, candidate, candidateHash);
    if (!snap.ok()) return snap.error();
    auto merge = stageMerge(service, target, snap->revision.id.str(), scope);
    if (!merge.ok()) return merge.error();
    StagedPromotion out{snap->revision.id, snap->revision.envelopeHash, snap->revision.author, std::nullopt, std::move(merge).take()};
    if (options.checkHarmony) {  // MG-1240: read the merge base; its errors are staging errors (nothing partial)
        auto base = service.snapshotAt(out.merge.baseRevision.str());
        if (!base.ok()) return base.error();
        out.interference = harmonicInterference(base->envelope.score, out.merge.current.score,
                                                mergedPartOf(snap->envelope.score, out.merge));
    }
    if (auto meta = service.revisionMetadata(snap->revision.id.str()); meta.ok()) out.provider = meta->provider;
    return out;
}

Result<CommitResult> commitPromotion(DocumentBridge& person, const StagedPromotion& staged, std::string label) {
    if (!staged.merge.clean())
        return Error{"ws.merge.conflicts", std::to_string(staged.merge.conflicts.size()) + " conflict(s) must be resolved before accepting"};
    return person.promote(staged.merge.proposed, staged.merge.currentToken, staged.candidate, staged.candidateHash, std::move(label),
                          staged.merge.target.id);
}

}  // namespace mg::ws
