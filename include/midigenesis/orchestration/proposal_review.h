#pragma once
// Proposal review guard (MG-1581). Contract: specs/1581-mg-1581-proposal-review-musician-guard/spec.md.
// Partial accept: each operation of a proposal's note patch is replayed alone with the MG-365 conflict check (prepared on
// the proposal's version, checked against the current one) and the MG-362 patch checks; the usable operations are
// revalidated on the current version and committed by the person in one version, the clashing ones are returned pending
// and linked to the original by its patch hash in one `proposal.partial` record written in the same store transaction.
// One cell conflict: concurrent role edits whose MG-365 merge defers one against another are one conflict; the person's
// choice is committed (revalidated) and the other edit is recorded as declined (`proposal.declined`, same transaction).
// Nothing is merged automatically; a moved head is refused by the workspace (ws.service.stale). Qt-free, offline.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/conflict_resolution.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kProposalPartialEvent = "proposal.partial";
inline constexpr const char* kProposalDeclinedEvent = "proposal.declined";
inline constexpr const char* kProposalPartialSchema = "mg.proposal.partial/1";
inline constexpr const char* kProposalDeclinedSchema = "mg.proposal.declined/1";

struct ClashSplit {
    NotePatch usable, clashing;
    std::vector<int> clashBars;       // 1-based, ascending, unique
    std::vector<std::string> reasons; // one per clashing operation, e.g. "add Bass bar 5: write Bass@5"
    std::string sourceHash;           // notePatchHash of the whole proposal
    std::string message;              // "" without clashes; else names the clashing bars
};
// `base` = the version the proposal was prepared on, `head` = the current version.
ClashSplit splitClashingProposal(const ws::RevisionEnvelope& base, const ws::RevisionEnvelope& head, const NotePatch& proposal);

struct PartialAccept {
    ws::CommitResult commit;
    ClashSplit split;
    std::string appliedHash;  // notePatchHash(split.usable)
};
// Errors: review.empty (empty proposal), review.all_clash (every part clashes; the message names the bars),
// review.revalidate (the usable part fails MG-362 on the current version), ws.* (snapshot, commit, stale).
Result<PartialAccept> acceptNonClashingParts(ws::WorkspaceService& service, ws::IdGenerator& ids, std::string_view branch,
                                             const ws::RevisionEnvelope& base, const NotePatch& proposal, const ws::Actor& caller,
                                             ws::UtcTime at);

struct CellConflict {
    std::string first, second;  // proposal ids: `second` was deferred against `first`
    std::vector<ConflictReason> reasons;
};
// One conflict per proposal that the MG-365 merge defers against an earlier kept one.
std::vector<CellConflict> roleEditConflicts(const ws::RevisionEnvelope& base, const std::vector<ConcurrentProposal>& proposals,
                                            const IngestScope& scope);

struct RoleEditChoice {
    ws::CommitResult commit;
    std::string chosen, declined, declinedHash;
};
// Commits the chosen edit of `conflict` (revalidated on the current version) and records the other as declined.
// Errors: review.unknown_edit (chosen is neither edit, or an edit id is not among `proposals`), review.revalidate, ws.*.
Result<RoleEditChoice> chooseRoleEdit(ws::WorkspaceService& service, ws::IdGenerator& ids, std::string_view branch,
                                      const CellConflict& conflict, const std::vector<ConcurrentProposal>& proposals,
                                      std::string_view chosen, const ws::Actor& caller, ws::UtcTime at);

}  // namespace mg::orch
