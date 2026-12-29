#pragma once
// Reject and retain (MG-509). Contract: specs/509-mg-509-reject-and-retain/contracts/candidate-rejection.md.
// The person rejects a compared candidate WITHOUT deleting its musical material: the decision is one append-only
// `candidate.rejected` record (subject = the candidate version; schema mg.rejection/1: candidate, content hash, MG-363
// record, rationale, actor) written in one transaction; no version, branch, content or name changes. The rejection is
// reversible: `candidate.reinstated` withdraws it (the history keeps both records). The current disposition is the fold
// of these records. A rejection is deliberately not a decision row: MG-389 keeps every version a decision row names,
// so a decision row would pin the candidate against the person's explicit cleanup. Removing a rejected candidate's
// material is only ever the explicit, previewed MG-389 cleanup (WorkspaceService::cleanupCandidates with the
// confirmation code), which this module offers but never performs. Records carry ids, hashes and the person's
// rationale only. Part of mg_core: no Qt, no network.
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/candidate_branch.h"
#include "midigenesis/workspace/storage_budget.h"

namespace mg::orch {

// Event kinds ws::kCandidateRejectedEvent / ws::kCandidateReinstatedEvent (storage_budget.h: MG-389 marks rejections).
inline constexpr const char* kRejectionSchema = ws::kRejectionSchema;

// MG-4888: the payload of a candidate.rejected / candidate.reinstated record, for every writer of one (the window and
// `studio proposals reject`). `recordHash` is left out when empty. Pure.
std::string rejectionPayload(const ws::RevisionId& candidate, const std::string& candidateHash, const std::string& recordHash,
                             const ws::Actor& caller, const std::string& rationale);

// MG-2900: adds the candidate.rejected record to an open transaction, so that a rejection made in another place (the approval
// inbox) is stored together with that place's own record. Adds nothing when the version is already rejected. `actor` is an
// actor label. Errors: ws.store.*.
Status appendRejection(ws::StoreTransaction& t, ws::IdGenerator& ids, const ws::RevisionId& candidate, const std::string& candidateHash,
                       const std::string& recordHash, const std::string& actor, const std::string& rationale, ws::UtcTime at);

struct RejectionEntry {
    std::string kind;  // "rejected" | "reinstated"
    ws::EventId event;  // empty for a rejection that an older program saved only with its composer session
    std::string actor;
    std::string rationale;
    ws::UtcTime at;
};

struct CandidateDisposition {
    ws::RevisionId candidate;
    std::string candidateHash;
    bool rejected = false;
    std::vector<RejectionEntry> history;  // oldest first
};

// The person rejects the selection (MG-507 selection: version id or MG-363 record hash plus expected content).
// Errors: resolveSelection errors, cand.reject.already, cand.reject.text (rationale > 2000 bytes), ws.service.read_only,
// ws.service.not_permitted, ws.store.*. Nothing else is written. MG-2900: a rejection known only from the composer session's
// saved state is not "already": it gets its record.
Result<CandidateDisposition> rejectCandidate(ws::WorkspaceService& service, ws::IdGenerator& ids, const CandidateSelection& selection,
                                             std::string rationale, const ws::Actor& caller, ws::UtcTime at);
// Withdraws the current rejection. Errors: cand.reject.not_rejected, ws.service.revision, cand.reject.text,
// ws.service.read_only, ws.service.not_permitted, ws.store.*.
Result<CandidateDisposition> reinstateCandidate(ws::WorkspaceService& service, ws::IdGenerator& ids, const ws::RevisionId& candidate,
                                                std::string rationale, const ws::Actor& caller, ws::UtcTime at);
// Reads only (works read-only). MG-2900: rejections of every place, read with ws::rejectionSteps. Errors: ws.store.*.
Result<CandidateDisposition> candidateDisposition(ws::WorkspaceService& service, const ws::RevisionId& candidate);
// Every candidate whose current disposition is rejected, newest rejection first.
Result<std::vector<CandidateDisposition>> rejectedCandidates(ws::WorkspaceService& service);

struct RejectionOptions {
    bool canReinstate = false;               // currently rejected
    bool materialRetained = false;           // the candidate version still loads and verifies
    bool cleanupEligible = false;            // MG-389 would allow removing it
    std::vector<std::string> cleanupReasons; // why not (MG-389 reasons), empty when eligible
    std::optional<ws::CleanupPlan> cleanupPreview;  // exact plan when eligible (confirm with its code)
};
// Reads only. Errors: ws.service.revision, ws.store.*.
Result<RejectionOptions> rejectionOptions(ws::WorkspaceService& service, const ws::RevisionId& candidate);

}  // namespace mg::orch
