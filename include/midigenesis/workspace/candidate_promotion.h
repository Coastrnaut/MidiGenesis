#pragma once
// Candidate promotion (MG-388). Contract: specs/388-mg-388-candidate-promotion/contracts/candidate-promotion.md.
// A candidate is an assistant's saved version (author agent:<role>) on a non-main branch: MG-329 workbench, MG-330
// composer, MG-331 assistant and MG-363 role candidates are saved this way after validation. Two promotions:
// (1) WorkspaceService::promoteCandidate keeps it as a named alternative (one save, see service.h);
// (2) stagePromotion stages it as a patch against a target branch with the MG-384 three-way merge (writes nothing) and
// commitPromotion is the person's compare-and-commit with the candidate as second parent and a `promote` decision; the
// promoted version keeps the candidate's provider label (MG-2547 model credit).
// Both verify the candidate's content against the hash the person chose. Part of mg_core: no Qt, no network.
// MG-1240: stagePromotion also lists harmonic-interference findings (merge_conflicts.h) computed from the merge base,
// the target and the candidate notes this merge takes, for the person to review; advisory, commitPromotion is unchanged.
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/changed_since_draft.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

struct CandidateVersion {
    RevisionId revision;
    std::uint64_t sequence = 0;
    std::string branch;  // branch name holding it (its head)
    std::string hash;    // envelope content hash
    std::string role;    // assistant role
    std::optional<ProviderRef> provider;
    std::string reason;  // label stored with the version
};
// Heads of non-main, non-archived branches authored by an assistant, newest first. Errors: ws.store.*, ws.service.*.
Result<std::vector<CandidateVersion>> listCandidateVersions(WorkspaceService& service);

// Checks that `candidate` is an assistant's version whose content equals `candidateHash` and verifies (reads only).
// Errors: ws.service.revision, ws.promote.candidate, ws.promote.hash, ws.blob.*, ws.envelope.*, ws.store.*.
Result<Snapshot> verifyCandidate(WorkspaceService& service, std::string_view candidate, std::string_view candidateHash);

struct StagedPromotion {
    RevisionId candidate;
    std::string candidateHash;
    std::string author;  // agent:<role>
    std::optional<ProviderRef> provider;
    StagedMerge merge;   // target <- candidate
    std::vector<HarmonicInterference> interference;  // MG-1240, sorted by track id; advisory
    ChangedSinceDraft changed;                       // MG-4737: what the person should know before accepting; advisory
};
struct PromotionStageOptions {
    bool checkHarmony = true;  // MG-1240 harmonic-interference check (false only for the planted-failure test)
    bool checkSinceDraft = true;  // MG-4737 `changed` (false where only the state of a proposal is asked for, such as a list)
};
// Reads only. Errors: verifyCandidate errors, ws.merge.* (no_ancestor, nothing, scope), ws.service.branch.
Result<StagedPromotion> stagePromotion(WorkspaceService& service, std::string_view target, std::string_view candidate,
                                       std::string_view candidateHash, const MergeScope& scope = {},
                                       const PromotionStageOptions& options = {});
// The person's acceptance on the bridge's branch (must be the staged target). Errors: ws.merge.conflicts, ws.bridge.*,
// ws.service.{stale,locked,read_only}.
Result<CommitResult> commitPromotion(DocumentBridge& person, const StagedPromotion& staged, std::string label);

}  // namespace mg::ws
