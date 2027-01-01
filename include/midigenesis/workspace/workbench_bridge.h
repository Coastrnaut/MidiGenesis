#pragma once
// Workbench bridge (MG-329). Contract: specs/329-mg-329-workbench-bridge/contracts/workbench-bridge.md; decision:
// docs/lab/engineering/rounds/round3/adr/0001-workspace.md ownership table (workbench proposals become persisted candidates; approve = commit
// request). The MG-293 offline workbench (orch::wb) is reused unchanged for proposals, preview, compare and revise.
// A successful preview becomes a candidate version: its envelope (score, plan state, constraints, locks) is hashed (the
// "preview hash") and, when the workspace is writable, persisted before it is shown as available - one agent_patch
// revision by agent:workbench on its own draft branch forked at the revision the preview was computed against (the
// service refuses agent commits to main). Accepting loads that stored candidate, verifies its hash, commits exactly that
// envelope as the person's approval prepared against the preview's base token (stale and lock checks by the service),
// and verifies the committed version's hash equals the preview hash. Candidates are never deleted here. Part of mg_core:
// no Qt, no network.
#include <optional>
#include <string>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/workbench.h"
#include "midigenesis/workspace/document_bridge.h"

namespace mg::ws {

inline constexpr const char* kWorkbenchAgentRole = "workbench";
inline constexpr const char* kWorkbenchBranchPrefix = "workbench/";
// MG-378 provider labels of the offline workbench (native algorithms, no model).
inline constexpr const char* kOfflineProviderProfile = "offline";
inline constexpr const char* kWorkbenchModelLabel = "native-workbench";

// A valid MG-378 ProviderRef from free-form labels: characters outside the allowed sets become '-', lengths are clipped
// and an empty model becomes "unreported". Empty when the result still fails validateProviderRef (for example a
// key-shaped label): such labels are never recorded.
std::optional<ProviderRef> makeProviderRef(std::string_view profile, std::string_view model);

struct WorkbenchPreview {
    std::string proposalId, txDigest;
    std::string baseToken;          // token of the version the preview was computed against
    RevisionId baseRevision;
    std::optional<BranchId> originBranch;  // MG-382: branch of the head the preview was computed on
    std::string previewHash;        // envelope content hash of the candidate
    std::string candidateBranch;    // draft branch name when saved
    std::optional<RevisionId> candidateRevision;
    bool saved = false;
    std::string saveError;          // why not saved (read-only, storage error)
    orch::wb::Preview preview;      // the unchanged MG-293 preview (diff, critic summaries)
    RevisionEnvelope candidate;     // in-memory candidate (equal to the stored one when saved)
};

// ---- shared candidate storage (MG-329; reused by the composer session bridge MG-330) ----
struct SavedCandidate {
    std::string branch;   // draft branch holding the candidate
    RevisionId revision;  // the candidate revision
    std::string hash;     // its envelope content hash
    BranchId origin;      // MG-382: the branch whose head the candidate was prepared on (pass to acceptStoredCandidate)
};
// Persists `candidate` as one agent_patch revision by agent:<agentRole> on a new draft branch "<stem>-<base sequence>"
// (suffix -2, -3, ... when taken) forked at `head`. MG-560: an empty draft of this stem already forked at `head` (left by
// a process that stopped between creating the branch and committing) is reused instead of creating another.
// MG-4378: `step` names the person's AI step this answer belongs to. The line is then always a new one, marked with the
// step, and the answer is stored on it as a proposal although it changes notes that an AI wrote.
// Errors: ws.service.*, ws.store.*, ws.workbench.name.
Result<SavedCandidate> saveCandidate(WorkspaceService& service, const Snapshot& head, const std::string& stem,
                                     const RevisionEnvelope& candidate, const std::string& agentRole, const std::string& reason,
                                     const std::string& scope = {}, const std::optional<ProviderRef>& provider = std::nullopt,
                                     const std::optional<PersonsStep>& step = std::nullopt);
// The stored candidate, verified against `hash`. Errors: ws.workbench.hash, ws.service.*, ws.blob.*, ws.envelope.*.
Result<RevisionEnvelope> loadStoredCandidate(WorkspaceService& service, const RevisionId& revision, const std::string& hash);
// Commits the stored candidate as the person's approval prepared against `baseToken`, then verifies the committed hash.
// MG-382: with `origin`, refused (ws.bridge.branch, nothing written) unless the bridge's branch is that branch.
// MG-378: the approval records the provider (profile, model) of the stored candidate version when it has one.
// MG-561: `alsoInTransaction` (optional) is stored in the same transaction as the approval's version.
Result<CommitResult> acceptStoredCandidate(DocumentBridge& bridge, const RevisionId& revision, const std::string& hash,
                                           std::string_view baseToken, std::string label,
                                           const std::optional<BranchId>& origin = std::nullopt,
                                           const TransactionHook& alsoInTransaction = {});

// The candidate's envelope on top of `head`: with a loadable plan mirror the plan is attached (MG-328
// compiledEnvelope), otherwise the score replaces the head's music (envelopeWithScore). Errors: ws.envelope.*.
Result<RevisionEnvelope> candidateEnvelope(const RevisionEnvelope& head, const Composition& candidate, std::string reason);

struct PreviewOptions {
    bool withCritic = true;
    bool persist = true;
};
// Errors: ws.workbench.refused (first wb::preview diagnostic in the message), ws.envelope.*. Storage problems while
// persisting do not fail the preview: saved=false and saveError explain them.
Result<WorkbenchPreview> previewOnWorkspace(WorkspaceService& service, const Snapshot& head, const orch::wb::Proposal& proposal,
                                            PreviewOptions options = {});
// The stored candidate, verified against the preview hash. Errors: ws.workbench.not_saved, ws.workbench.hash,
// ws.service.*, ws.blob.*, ws.envelope.*.
Result<RevisionEnvelope> loadCandidate(WorkspaceService& service, const WorkbenchPreview& preview);
// Commits the stored candidate as the person's approval on the bridge branch. Errors: loadCandidate errors,
// ws.bridge.*, ws.service.{stale,locked,read_only,not_permitted}, ws.workbench.hash (committed hash differs).
Result<CommitResult> acceptPreview(DocumentBridge& bridge, const WorkbenchPreview& preview, std::string label);

}  // namespace mg::ws
