#pragma once
// MG-1059 (Round 8 F14-a) FR-006/FR-013: acceptance of a scoped regeneration proposal (a core value, edit::ScopedProposal)
// through the workspace's single compare-and-commit path: the proposal's base token and its declared scope (selected
// tracks, [begin, end)). A moved head is refused with ws.service.stale (the message offers regenerating on the current
// version), a change outside the scope with ws.service.out_of_scope; nothing is retried, rebased or merged.
// Qt-free. Contract: specs/1059-mg-1059-scoped-regeneration-locks-crossing-notes/contracts/regen-scope.md.
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

// baseToken = proposal token; proposed = `head` with the proposal's result score (locks summary recomputed);
// declaredScope = {tracks, begin, end}; scope text = edit::regenScopeText; kind manual_edit.
Result<ChangeRequest> scopedChangeRequest(const edit::ScopedProposal& proposal, std::string branch,
                                          const RevisionEnvelope& head, std::string reason);

// Reads the branch head, builds the request and commits it as `caller`. Stale refusals keep ws.service.stale and append
// "; regenerate on the current version".
Result<CommitResult> acceptScopedProposal(WorkspaceService& service, const edit::ScopedProposal& proposal,
                                          std::string_view branch, const Actor& caller);

// MG-1060: accepts member `id` of `set`: rejected -> regen.proposal_rejected; stale or accepted -> ws.service.stale (with
// the regenerate hint); unknown -> regen.proposal_unknown; all refused before any service call. Otherwise
// acceptScopedProposal, then markAccepted (every other pending member becomes stale). Nothing stored on any error.
Result<CommitResult> acceptFromSet(WorkspaceService& service, edit::ProposalSet& set, edit::ProposalId id,
                                   std::string_view branch, const Actor& caller);

// MG-3022: report of a scoped edit, returned to the caller and never stored. Contract:
// specs/3022-mg-3022-cap-workspace-locks-scoped-edit-report-eng/contracts/scoped-edit-report.md. Every id list is in
// ascending note id order. intended = the notes the proposal changes inside its declared scope (added: only in the
// result, removed: only in the base, altered: in both with any field changed, a move included); outside = the notes it
// changes outside the scope; actual = the notes that differ between the stored head read right before and right after
// the one commit attempt (empty on refusal). agree (committed only) = intended and actual hold the same ids.
// priorKept (refusal only) = head revision and content hash equal before and after; absent when a read failed (the
// prior score could not be checked) and on success.
struct ScopedEditReport {
    bool committed = false;
    std::optional<CommitResult> result;
    std::optional<Error> refusal;
    std::vector<StableId> added, removed, altered, outside, actual;
    bool agree = false;
    RevisionId beforeRevision, afterRevision;
    std::string beforeHash, afterHash;  // RevisionRecord::envelopeHash of the head; empty when the read failed
    std::optional<bool> priorKept;
    // One line per part; each list names at most 20 ids, then "(+N more)" (describeNoteIds).
    std::string text() const;
};

// The reporting variants: they read the head, call acceptScopedProposal / acceptFromSet unchanged (same results and
// refusal codes), read the head again and describe what happened. They store nothing and never retry.
ScopedEditReport acceptScopedProposalReported(WorkspaceService& service, const edit::ScopedProposal& proposal,
                                              std::string_view branch, const Actor& caller);
ScopedEditReport acceptFromSetReported(WorkspaceService& service, edit::ProposalSet& set, edit::ProposalId id,
                                       std::string_view branch, const Actor& caller);
// MG-3022 FR-005: the same report around one commit attempt of `proposal` that the caller makes itself (the studio's
// develop-idea panel commits through its DocumentBridge, with its own label and waiting-edit rules). Reads the head of
// `branch` right before and right after `attempt`; stores nothing and never retries.
ScopedEditReport reportScopedAttempt(WorkspaceService& service, const edit::ScopedProposal& proposal, std::string_view branch,
                                     const std::function<Result<CommitResult>()>& attempt);
// Schema "mg.ws.scoped_edit_report/1".
Json scopedEditReportJson(const ScopedEditReport& report);

}  // namespace mg::ws
