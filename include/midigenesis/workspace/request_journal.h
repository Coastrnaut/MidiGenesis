#pragma once
// Request journal (MG-339 durable proposal receipt; extended by MG-340 and MG-341). Contract:
// specs/339-mg-339-durable-proposal-receipt/contracts/request-journal.md; decision: autocreator.md section 5 "Commit
// protocol and recovery" item 2.
// - recordReceipt stores a validated result in ONE store transaction: the proposed version's blobs, a mg.candidate/1
//   document, optional patch and (opt-in) raw response blobs, the candidate, a pending proposal, the attempt outcome
//   (completed, usage known or unknown), the task status waiting_review and a candidate.received event. The Receipt is
//   returned only after the commit succeeded, so a result is "available" only when it is durable at process level.
// - recover() marks dispatched attempts without a candidate uncertain (crash between response and commit), with their
//   tasks, one event each, idempotently. It never dispatches, retries or deletes anything.
// The journal performs no network access and never dispatches requests. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/durability.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

inline constexpr std::size_t kMaxProvenanceBytes = 4000;
inline constexpr std::size_t kMaxMetricsBytes = 65536;
inline constexpr std::size_t kMaxDiagnosticCode = 64;

struct ReceiptInput {
    AttemptId attempt;
    RevisionEnvelope proposed;               // the complete proposed version (validated against the task's base)
    std::optional<std::string> patch;        // optional exact patch bytes (blob kind patch)
    std::string metrics = "{}";              // JSON object, <= 64 KiB
    std::string provenance = "{}";           // JSON object, <= 4000 bytes: role, opaque profile id, model label, seed
    Usage usage;                             // unknown stays unknown
    std::optional<std::string> rawResponse;  // stored (kind response) only when the caller passes it explicitly
};

struct Receipt {
    CandidateId candidate;
    ProposalId proposal;
    std::string candidateHash;  // content hash of the mg.candidate/1 document (candidates.result_hash)
    std::string envelopeHash;   // content hash of the proposed version
    EventId event;
};

struct RecoveryReport {
    std::vector<AttemptId> markedUncertain;
};

struct AvailableProposal {
    ProposalRecord proposal;
    CandidateRecord candidate;
    RevisionEnvelope proposed;
    std::string envelopeHash;
};

// MG-340: write-ahead request intent.
struct IntentInput {
    TaskId task;
    std::int64_t reserveMicros = 0;                 // >= 0, conservative reservation
    bool billable = true;
    std::string requestDigest;                      // SHA-256 hex of the exact request bytes (64 lowercase hex)
    std::optional<std::int64_t> budgetLimitMicros;  // the session's limit; the intent is refused above it
    std::optional<AttemptId> retryOf;               // MG-341: an explicit retry of an earlier attempt
};
struct Intent {
    AttemptId attempt;
    EventId event;
    std::int64_t sessionCountedMicros = 0;  // session usage including this reservation
};
// Proof that the dispatch mark of an attempt is committed. Only RequestJournal::beginDispatch creates one; a sender
// (provider transport) takes a permit, so no request can be sent without a recorded intent and dispatch mark.
class DispatchPermit {
public:
    const AttemptId& attempt() const { return attempt_; }
    const std::string& requestDigest() const { return digest_; }

private:
    friend class RequestJournal;
    DispatchPermit(AttemptId a, std::string d) : attempt_(std::move(a)), digest_(std::move(d)) {}
    AttemptId attempt_;
    std::string digest_;
};
struct BudgetUsage {
    std::int64_t countedMicros = 0;       // what the limit is compared with
    std::int64_t reservedOpenMicros = 0;  // intent, dispatched and uncertain reservations
    std::int64_t knownSpentMicros = 0;    // reported costs
    std::size_t attempts = 0;
};
// Amount an attempt counts against its session's budget (rules in specs/340-.../data-model.md).
std::int64_t countedMicros(const AttemptRecord& a, const std::optional<JournalEntry>& e);

class RequestJournal {
public:
    using Clock = std::function<UtcTime()>;
    explicit RequestJournal(WorkspaceStore& store, IdGenerator& ids = processIdGenerator(), Clock clock = {});

    // Errors: ws.journal.not_found (attempt/task), ws.journal.state (attempt not dispatched), ws.journal.invalid
    // (envelope, locks against the base, provenance/metrics), ws.service.read_only, ws.envelope.*, ws.store.*.
    Result<Receipt> recordReceipt(const ReceiptInput& in);
    // A dispatched attempt whose response failed validation: attempt failed, task failed, attempt.failed event with
    // the diagnostic code only (1..64 of [a-z0-9._-]); no response body is stored.
    Status recordFailure(const AttemptId& attempt, const std::string& code, const Usage& usage);
    // Idempotent; never dispatches.
    Result<RecoveryReport> recover();
    Result<std::vector<ProposalRecord>> availableProposals(std::size_t limit);  // pending, oldest first
    Result<AvailableProposal> proposal(const ProposalId& id);                   // verified decode of the candidate

    // ---- MG-340 request intent ----
    // Persistence failures pause new intents (MG-337 FR-007). nullptr disables. The tracker must outlive the journal.
    void setSaveTracker(const SaveTracker* tracker) { tracker_ = tracker; }
    // Attempt (state intent, reservation) + journal entry + attempt.intent event in one transaction.
    // Errors: ws.journal.invalid, ws.journal.not_found, ws.journal.budget, ws.journal.persistence, ws.service.read_only, ws.store.*.
    Result<Intent> recordIntent(const IntentInput& in);
    // intent -> dispatched (compare-and-set) + dispatched_at + attempt.dispatched event, committed before returning.
    // Errors: ws.journal.state (not in state intent: never dispatched twice), ws.journal.not_found, ws.store.*.
    Result<DispatchPermit> beginDispatch(const AttemptId& attempt);
    // beginDispatch, then send(permit) only if the mark committed. The sender's own failure is returned as is; the
    // attempt then stays dispatched (outcome unknown) until a receipt, failure or recovery records it.
    Status dispatch(const AttemptId& attempt, const std::function<Status(const DispatchPermit&)>& send);
    Result<BudgetUsage> budgetUsage(const SessionId& session);

    WorkspaceStore& store() { return *store_; }

protected:
    UtcTime now() const;
    const SaveTracker* tracker_ = nullptr;
    WorkspaceStore* store_;
    IdGenerator* ids_;
    Clock clock_;
};

// Canonical mg.candidate/1 document bytes for a proposed version.
std::string candidateDocument(const RevisionId& base, const TaskId& task, const std::string& envelopeHash);

}  // namespace mg::ws
