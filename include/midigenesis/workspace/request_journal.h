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
// Task status and the MG-357/359 lifecycle: a task of an orchestration session (policy mg.session/1) is moved ONLY by
// appending its next task.transition event (permitted actor per the MG-357 table) together with the tasks.status
// projection, in the journal's own transaction, so SessionService::load always replays to the stored status. Receipt:
// running -> waiting_approval (system submit_for_review) or uncertain -> waiting_approval (system reconcile); failure
// and incomplete response: running -> failed (system); recover: running -> uncertain (system mark_uncertain); the
// person's retry: uncertain/failed/interrupted -> queued; abandon: -> cancelled (user). beginDispatch requires an active
// session and a running task (a ready task is started by the system) and records the MG-359 task.dispatch_intent, so the
// restart rule marks the task uncertain after a crash; otherwise it refuses with ws.journal.task_state and nothing is
// sent. An outcome with no legal move (e.g. a late receipt for an interrupted task, or a paused session) leaves the task
// untouched; the journal event then carries "task_lifecycle":"no_legal_move". Tasks outside orchestration sessions (no
// lifecycle history) keep the MG-339..341 status projection.
// The journal performs no network access and never dispatches requests. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <functional>
#include <string_view>
#include <utility>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/durability.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

inline constexpr std::size_t kMaxProvenanceBytes = 4000;
inline constexpr std::size_t kMaxMetricsBytes = 65536;
inline constexpr std::size_t kMaxDiagnosticCode = 64;

// MG-2986: the provider's own answer kept beside a native (offline) fallback result. It is validated exactly like the
// main result and stored as a second candidate and pending proposal of the same attempt, in the same transaction.
struct ReceiptAlternate {
    RevisionEnvelope proposed;      // the complete proposed version of the provider's answer
    std::string provenance = "{}";  // JSON object, <= 4000 bytes after the journal's link keys are added
};

struct ReceiptInput {
    AttemptId attempt;
    RevisionEnvelope proposed;               // the complete proposed version (validated against the task's base)
    std::optional<std::string> patch;        // optional exact patch bytes (blob kind patch)
    std::string metrics = "{}";              // JSON object, <= 64 KiB
    std::string provenance = "{}";           // JSON object, <= 4000 bytes: role, opaque profile id, model label, seed
    Usage usage;                             // unknown stays unknown
    std::optional<std::string> rawResponse;  // stored (kind response) only when the caller passes it explicitly
    // MG-2986: the main result came from the native fallback (its provenance gets source=native_fallback), and the
    // provider's answer may be kept as `alternate` (only with nativeFallback). Without both, storage is unchanged.
    bool nativeFallback = false;
    std::optional<ReceiptAlternate> alternate;
};

struct Receipt {
    CandidateId candidate;
    ProposalId proposal;
    std::string candidateHash;  // content hash of the mg.candidate/1 document (candidates.result_hash)
    std::string envelopeHash;   // content hash of the proposed version
    EventId event;
    std::optional<CandidateId> alternateCandidate;  // MG-2986: set only when an alternate was stored
    std::optional<ProposalId> alternateProposal;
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
    // Integration with the MG-485 provider budget ledger (migration 0006): a reserved provider attempt that holds this
    // request's money reservation. The journal then keeps no reservation of its own (reserveMicros must be 0) and
    // every journal total reads the charge from the ledger row, so the request is charged exactly once.
    std::optional<ProviderAttemptId> providerAttempt;
};
struct Intent {
    AttemptId attempt;
    EventId event;
    std::int64_t sessionCountedMicros = 0;  // session usage including this reservation
};
// Proof that the dispatch mark of an attempt is committed. Only RequestJournal::beginDispatch creates one; a sender
// (provider transport) takes a permit, so no request can be sent without a recorded intent and dispatch mark.
// Move-only and single-use: it cannot be copied, a moved-from permit is spent, and consume() succeeds once, so a faulty
// transport cannot send twice on one permit (one committed dispatch mark = at most one request).
class DispatchPermit {
public:
    DispatchPermit(const DispatchPermit&) = delete;
    DispatchPermit& operator=(const DispatchPermit&) = delete;
    DispatchPermit(DispatchPermit&& other) noexcept
        : attempt_(std::move(other.attempt_)), digest_(std::move(other.digest_)), live_(std::exchange(other.live_, false)) {}
    DispatchPermit& operator=(DispatchPermit&& other) noexcept {
        if (this != &other) {
            attempt_ = std::move(other.attempt_);
            digest_ = std::move(other.digest_);
            live_ = std::exchange(other.live_, false);
        }
        return *this;
    }
    ~DispatchPermit() = default;

    const AttemptId& attempt() const { return attempt_; }
    const std::string& requestDigest() const { return digest_; }
    bool valid() const { return live_; }  // false once consumed or moved from
    // Spends the permit immediately before the request bytes are sent. Errors: ws.journal.permit_spent (already
    // consumed or moved from: the transport must not send).
    Status consume() {
        if (!live_) return Status::fail("ws.journal.permit_spent", "this dispatch permit was already used; a permit allows one send");
        live_ = false;
        return okStatus();
    }

private:
    friend class RequestJournal;
    DispatchPermit(AttemptId a, std::string d) : attempt_(std::move(a)), digest_(std::move(d)) {}
    AttemptId attempt_;
    std::string digest_;
    bool live_ = true;
};
struct JournalBudgetUsage {
    std::int64_t countedMicros = 0;       // what the limit is compared with
    std::int64_t reservedOpenMicros = 0;  // intent, dispatched and uncertain reservations
    std::int64_t knownSpentMicros = 0;    // reported costs
    std::size_t attempts = 0;
};
// Amount an attempt counts against its session's budget (rules in specs/340-.../data-model.md).
std::int64_t countedMicros(const AttemptRecord& a, const std::optional<JournalEntry>& e);

// MG-341: what is known about a request. Exactly one per attempt (specs/341-.../data-model.md).
enum class Outcome { NeverSent, InFlight, Unknown, ResponseIncomplete, Committed, Failed, Cancelled };
std::string_view outcomeName(Outcome o);  // never_sent | in_flight | unknown | response_incomplete | committed | failed | cancelled
Outcome classifyOutcome(const AttemptRecord& a, const std::optional<JournalEntry>& e, bool hasCandidate);

// An unresolved request the person must decide about; never decided automatically.
struct PendingDecision {
    AttemptRecord attempt;
    Outcome outcome = Outcome::Unknown;
    bool billable = true;
    std::vector<Resolution> choices;  // never_sent: send, abandon; unknown / response_incomplete: retry, abandon
    std::string explanation;          // plain sentence: what happened and whether a charge may already have occurred
};
struct ResolveOptions {
    bool acknowledgePossibleDuplicateCharge = false;  // required to retry a billable unknown/incomplete request
    std::optional<std::string> newRequestDigest;      // retry: rebuilt request; default the old digest
    std::optional<std::int64_t> reserveMicros;        // retry: default the old reservation
    std::optional<std::int64_t> budgetLimitMicros;    // retry: refused above the session limit
    // MG-370/MG-371: the caller (pause, cancel) moves the task itself through its MG-359 session; the resolution then
    // makes no task move at all (the attempt.resolved event records "task_lifecycle":"kept_by_caller"). Without it, an
    // orchestration task is moved by the journal through the MG-357 lifecycle (retry: retry_uncertain / retry / resume;
    // abandon: cancel), never by writing tasks.status alone.
    bool keepTaskStatus = false;
};
struct ResolveResult {
    Resolution resolution = Resolution::Abandon;
    AttemptId attempt;
    std::optional<AttemptId> retryAttempt;  // the new intent (retry only); dispatch it through dispatch()
    EventId event;
};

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
    // beginDispatch, then send(permit) only if the mark committed; the permit is moved into the sender (it cannot be
    // kept or copied). The sender's own failure is returned as is; the attempt then stays dispatched (outcome unknown)
    // until a receipt, failure or recovery records it.
    Status dispatch(const AttemptId& attempt, const std::function<Status(DispatchPermit)>& send);
    // The session's journal view. Attempts linked to a provider ledger attempt count that row's charge (never a copy).
    Result<JournalBudgetUsage> budgetUsage(const SessionId& session, Status* whole = nullptr);  // MG-5313: `whole`: was everything read to its end?
    // The single accounted total for a request session whose provider calls are charged to the MG-485 session budget
    // `budgetLabel`: every ledger attempt of that budget counted once by the ledger's own charge rule, plus the journal
    // attempts of `session` that hold their own reservation (no provider link). Errors: ws.budget.no_session, ws.store.*.
    Result<std::int64_t> accountedMicros(const SessionId& session, std::string_view budgetLabel);

    // ---- MG-341 in-flight uncertainty ----
    // A dispatched request whose response ended early (e.g. a stream without its completion marker): attempt failed,
    // response_state incomplete, task failed, attempt.incomplete event. Errors: ws.journal.state|invalid|not_found.
    Status recordIncomplete(const AttemptId& attempt, const std::string& code, const Usage& usage);
    // Unresolved never_sent, unknown and response_incomplete attempts, oldest first. Read-only: never sends or writes.
    Result<std::vector<PendingDecision>> pendingDecisions(std::size_t limit);
    // The person's explicit choice, recorded with the actor label and an attempt.resolved event in one transaction.
    // Errors: ws.journal.not_permitted (not a person), ws.journal.choice (not offered), ws.journal.state (already
    // resolved or no longer pending), ws.journal.confirmation (billable retry without acknowledgement),
    // ws.journal.budget, ws.journal.invalid, ws.journal.not_found, ws.service.read_only, ws.store.*.
    Result<ResolveResult> resolve(const AttemptId& attempt, Resolution choice, const Actor& actor, const ResolveOptions& options = {});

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
