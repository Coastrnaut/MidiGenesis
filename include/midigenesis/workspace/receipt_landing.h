#pragma once
// Receipt landing and restore (MG-2448, extends MG-339). Contract:
// specs/2448-mg-2448-extends-mg-339-durable-proposal-receipt/contracts/receipt-landing.md.
// editLanding answers "did this timed-out (or received) edit land on my song?" from stored records only: the stored
// candidate's base must equal its task's base (candidate base assertion), the head's notes are compared with the base
// version's notes (pre/post score identity) and the branch's first-parent line from the head back to the base is
// searched for a version whose notes equal the candidate's proposed notes. restoreReceipt returns the 0 or 1 stored
// candidate of a request with its proposed version (hashes verified) and its Original: the exact stored base version,
// read by id and hash-checked, never the branch's latest head. Both store nothing, never dispatch, retry or resend a
// request and contact no provider. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

enum class LandingState { Landed, ReceivedNotLanded, NotLandedUnchanged, NotLandedChanged };
std::string_view landingStateName(LandingState s);  // landed | received_not_landed | not_landed_unchanged | not_landed_changed

struct EditLanding {
    AttemptId attempt;
    TaskId task;
    std::string branch;
    std::string requestOutcome;  // MG-341 outcome name, context only
    RevisionId baseRevision, headRevision;
    std::string baseScoreHash, headScoreHash;
    bool scoreUnchanged = false;  // head notes identical to the base's (pre/post score identity)
    std::optional<CandidateId> candidate;
    std::string proposedScoreHash;  // when a candidate is stored
    std::optional<RevisionId> landedRevision;
    bool baseIsAncestor = true;  // false: the first-parent walk from the head did not reach the base
    LandingState state = LandingState::NotLandedUnchanged;
    std::string text() const;
};

struct RestoredReceipt {
    std::size_t count = 0;  // stored candidates of the request: 0 or 1
    std::optional<CandidateRecord> candidate;
    std::optional<RevisionEnvelope> proposed;
    std::string proposedHash;          // envelope hash, recomputed and equal to the candidate document's
    std::optional<RevisionId> original;  // the candidate's base version
    std::string originalHash;          // its stored envelope hash, checked against the decoded content
};

// Errors: ws.landing.not_found, ws.landing.base_mismatch, ws.landing.branch, ws.envelope.*, ws.blob.*, ws.store.*.
Result<EditLanding> editLanding(WorkspaceService& song, const AttemptId& attempt, std::string_view branch);
// Errors: ws.landing.not_found, ws.landing.base_mismatch, ws.landing.original, ws.envelope.*, ws.blob.*, ws.store.*.
Result<RestoredReceipt> restoreReceipt(WorkspaceService& song, const AttemptId& attempt);

}  // namespace mg::ws
