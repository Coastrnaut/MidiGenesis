#pragma once
// Provider budget ledger (MG-485). Contract: specs/485-mg-485-provider-budget-ledger/contracts/provider-budget.md.
// Durable session and per-role provider budgets in the workspace (migration 0002). Before a request is sent its
// worst-case usage is reserved against the role budget and the session budget inside ONE store write transaction
// (charges + open reservations + this reservation <= every limit), so concurrent callers - through the MG-324 writer
// queue or through separate store handles, whose write transactions are exclusive - cannot together overspend a limit.
// Attempts are settled with reported usage (or charged at their reservation when usage is unknown or the outcome is
// uncertain); attempts left open by a crash are recovered as uncertain and stay charged. Nothing here sends, retries or
// re-reserves on its own. Rows hold labels, opaque profile ids and codes only - never prompts, responses, credentials,
// account e-mail or personal paths. Part of mg_core: no Qt, no network.
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

class WriterQueue;

inline constexpr std::int64_t kMaxReservedTokens = 1'000'000'000'000;   // per attempt and per limit
inline constexpr std::int64_t kMaxCostMicros = 1'000'000'000'000'000;   // per attempt and per limit

// MG-4650: the person's limits against what one song used in all its studio windows (contract
// specs/4650-mg-4650-studio-limits-reach-overspend/contracts/song-span-check.md). A restart opens a new studio period, so a check
// of the window's own period alone would start the count again. Counted: the session budgets whose label starts with
// `labelPrefix`; of them the attempts of `way` (profile text equal to the way, or starting with "<way>:") created after the newest
// budget.renewed of such a budget, and every attempt still open whatever its time; each charged by attemptCharge. A read that fails
// is the answer (never a total of zero).
struct SongSpan {
    std::string labelPrefix = "studio ";  // 1..16 printable bytes
    std::string way;                      // "claude" or "local_compatible"
    std::int64_t maxRequests = 0;         // 0 = no limit; same ranges as BudgetLimitValues
    std::int64_t maxTotalTokens = 0;      // input (with retained context) + output
    std::int64_t maxCostMicros = 0;
    std::string currency = "USD";         // 1..8 bytes, for the sentence
    std::string requestsPlace, tokensPlace, costPlace;  // where each limit is set, plain words, at most 96 bytes each
    // FR-014 (rulings 480, 481): the moment this studio first checked the person's limits for this way (kept beside the person's
    // settings; never moved by a change of a limit). Only attempts created at or after the newest of it, the newest renewal and
    // the song's newest Start a new count (kSongCountRestartedKind) count. Absent: from the newest renewal or restart, as before.
    // A check whose own clock is behind it, or behind the song's newest restart, is refused (a clock set back never makes room).
    std::optional<UtcTime> countFrom;
    std::string countFromError;  // non-empty: the moment could not be read (the cause); refused, never "now"
    bool countFromUnwritable = false;  // A40: the first check could not keep its moment (the way out is the folder, not the file)
    bool songsWithoutFolder = false;   // MG-5309: one count for all songs without a song folder; changes the words of a refusal only
};
inline constexpr const char* kSongExceededCode = "ws.budget.song_exceeded";
inline constexpr const char* kSongCostUnknownCode = "ws.budget.song_cost_unknown";
inline constexpr const char* kSongCountRestartedKind = "budget.count_restarted";  // FR-016: the person's Start a new count
inline constexpr const char* kSongCountUnknownCode = "ws.budget.song_count_unknown";  // FR-014: moment unreadable or clock behind it
inline bool isSongRefusal(const std::string& code) {
    return code == kSongExceededCode || code == kSongCostUnknownCode || code == kSongCountUnknownCode;
}

struct ReservationRequest {
    std::string sessionLabel;     // the session budget to charge (must exist)
    std::string role;             // 1..32; charged to its role budget too when one exists
    std::string providerProfile;  // opaque MG-483 profile id, 1..64
    std::string model;            // label, <= 128 bytes
    std::int64_t inputTokens = 0;  // worst case
    std::int64_t outputTokens = 0;
    std::optional<std::int64_t> costMicros;  // worst case; nullopt = unknown (refused under a cost limit)
    // MG-2529: input tokens the conversation already holds; added to inputTokens for every input-token check and charged
    // with the reservation (0..kMaxReservedTokens).
    std::int64_t retainedContextTokens = 0;
    std::optional<SongSpan> span;  // MG-4650: absent = admitted as before
};


enum class SettleOutcome { Completed, FailedUnsent, FailedSent, Cancelled };

struct Settlement {
    SettleOutcome outcome = SettleOutcome::Completed;
    bool usageKnown = false;  // the provider reported usage
    std::int64_t inputTokens = 0;   // input + cache creation + cache read
    std::int64_t outputTokens = 0;
    std::optional<std::int64_t> costMicros;  // estimate from user prices for the reported usage; nullopt = unknown
    std::string failureCode;  // <= 64 bytes, empty on success
};

// What one attempt counts against its budgets (data-model.md "Charge of one attempt").
struct AttemptCharge {
    std::int64_t requests = 0;
    std::int64_t inputTokens = 0;
    std::int64_t outputTokens = 0;
    std::optional<std::int64_t> costMicros;  // nullopt = unknown
};
AttemptCharge attemptCharge(const ProviderAttemptRecord& a);

// MG-2529: the answer for a plan of N worst-case calls of one shape (read-only; never an admission).
struct PlanEligibility {
    bool eligible = false;
    int callsRequested = 0;   // 1..10000
    int callsThatFit = 0;     // 0..callsRequested
    std::string bindingLimit; // requests | input_tokens | output_tokens | cost | cost_policy | breaker | "" when eligible
    std::string bindingBudget;  // session | role | "" when eligible
    std::string code;         // the refusal code of the first call that does not fit ("" when eligible)
    std::string message;
};

// MG-2529: a session's attempts grouped for the person after a limit. Every attempt is in exactly one group.
struct UncertaintyGroupEntry {
    ProviderAttemptId id;
    std::string role;
    std::string model;
    bool mock = false;  // a mock:/replay: provider profile; never a real model's result
};
struct UncertaintyGroup {
    std::vector<UncertaintyGroupEntry> attempts;
    AttemptCharge charge;  // sum of the attempts' charges (costMicros nullopt when any is unknown)
};
struct UncertaintyView {
    std::string sessionLabel;
    // uncertain, retained, completed_no_result, failed, cancelled, open (this order)
    std::vector<std::pair<std::string, UncertaintyGroup>> groups;
};
// MG-2725: the outcome of verifyUncertain. sent is always 0 (nothing is sent).
struct VerifyHeld {
    ProviderAttemptId attempt;
    std::string reason;
    bool mock = false;
};
struct VerifyReport {
    std::vector<ProviderAttemptId> reconciledCompleted, reconciledUnsent;
    std::vector<VerifyHeld> held;
    int sent = 0;
};
inline constexpr int kMaxPlanCalls = 10000;
inline constexpr int kMaxBreakerThreshold = 1000;

struct BudgetUsage {
    std::int64_t requests = 0;
    std::int64_t inputTokens = 0;
    std::int64_t outputTokens = 0;
    std::int64_t knownCostMicros = 0;  // a lower bound when unknownCostAttempts > 0
    int unknownCostAttempts = 0;
    int attempts = 0;
    int openAttempts = 0;       // reserved or dispatched
    int uncertainAttempts = 0;
    int overruns = 0;
    std::string currency;
};
BudgetUsage sumUsage(const std::vector<ProviderAttemptRecord>& attempts);

// MG-1319: what a reservation would meet, without making it.
struct AdmissionCheck {
    bool admitted = true;
    std::string code;       // ws.budget.exceeded | cost_unknown | cost_policy | breaker_open; empty when admitted
    std::string dimension;  // requests | input_tokens | output_tokens | cost | cost_policy | breaker; empty when admitted
    std::string budget;     // which budget refuses: session | role; empty when admitted
    std::string message;
};

class ProviderBudgetLedger {
public:
    using Clock = std::function<UtcTime()>;
    explicit ProviderBudgetLedger(WorkspaceStore& store, IdGenerator& ids = processIdGenerator(), Clock clock = {});

    // The session budget for `label`, created with `limits` when absent (an existing budget keeps its limits).
    // Errors: ws.budget.label, ws.budget.limits, ws.store.*.
    Result<ProviderBudgetRecord> openSession(std::string label, BudgetLimitValues limits);
    // A role budget under the session. Errors: ws.budget.no_session, ws.budget.role, ws.budget.exists, ws.budget.limits.
    Result<ProviderBudgetRecord> setRoleBudget(std::string_view label, std::string role, BudgetLimitValues limits);
    // Admission in one write transaction. Errors: ws.budget.no_session, ws.budget.exceeded, ws.budget.cost_unknown,
    // ws.budget.text, ws.budget.reservation, ws.store.read_only, ws.store.*.
    Result<ProviderAttemptRecord> reserve(const ReservationRequest& request);
    // MG-1319: the admission rule of `reserve` (role budget first, then session) from a read transaction; reserves and
    // writes nothing. Errors: as `reserve`, without ws.budget.exceeded and ws.budget.cost_unknown, which are the answer.
    Result<AdmissionCheck> check(const ReservationRequest& request);
    // reserved -> dispatched. Errors: ws.budget.attempt, ws.budget.state.
    Result<ProviderAttemptRecord> markDispatched(const ProviderAttemptId& id);
    // Final state. Errors: ws.budget.attempt, ws.budget.state (already settled), ws.budget.usage, ws.budget.text.
    Result<ProviderAttemptRecord> settle(const ProviderAttemptId& id, const Settlement& settlement);
    // Every reserved/dispatched attempt -> uncertain (charged at its reservation). Returns the count. Sends nothing.
    Result<int> recoverInterrupted();
    // MG-833: the same for the attempts of one session budget only (a missing budget recovers nothing). The studio
    // recovers its own record-only periods this way, leaving attempts linked to request-journal intents (MG-494, adopted
    // later by an explicit send) to the journal's own recovery.
    Result<int> recoverInterrupted(std::string_view sessionLabel);
    // MG-494 budget renewal: a person opens a new budget period `to` with explicit limits; the role budgets of `from` are
    // copied with their limits; `from` and its spending stay unchanged. One transaction with a `budget.renewed` event
    // (subject = the new session budget). Never automatic. Errors: ws.budget.not_permitted (not a user),
    // ws.budget.no_session, ws.budget.exists (`to` already exists), ws.budget.label, ws.budget.limits, ws.store.*.
    Result<ProviderBudgetRecord> renewSession(std::string_view from, std::string to, BudgetLimitValues limits, const Actor& actor);
    // MG-2529: the session's per-call cost ceiling (0 = none) and call breaker threshold K (0 = none). A person only;
    // records a `budget.guards_set` event. Errors: ws.budget.not_permitted, ws.budget.no_session, ws.budget.limits.
    Result<ProviderBudgetRecord> setGuards(std::string_view label, std::int64_t maxCallCostMicros, int breakerThreshold, const Actor& actor);
    // MG-2529: closes the breaker: a person only; writes `budget.breaker_reset` (subject = the session budget); the
    // consecutive failure count restarts after it. Sends nothing. Errors: ws.budget.not_permitted, ws.budget.no_session.
    Status resetBreaker(std::string_view label, const Actor& actor);
    // MG-4650 (FR-016, ruling 481): the person's "Start a new count" for this song: one `budget.count_restarted` event of the
    // session budget `label`. The song's total then counts from it, like a renewal (open reservations still count). Sends
    // nothing; another song's ledger is untouched. Errors: ws.budget.not_permitted (not the person), ws.budget.no_session.
    Status startNewSongCount(std::string_view label, const Actor& actor);
    // MG-2529: read-only: N calls of the request's shape, admitted cumulatively by the reserve() rule (breaker, cost
    // policy, role, session). N = 1 gives reserve()'s verdict and code. Never implies a later admission.
    // Errors: ws.budget.plan (calls outside 1..10000), ws.budget.text, ws.budget.reservation, ws.budget.no_session.
    Result<PlanEligibility> eligibility(const ReservationRequest& request, int calls);
    // MG-2529: read-only grouping of the session's attempts (see UncertaintyView). Errors: ws.budget.no_session.
    Result<UncertaintyView> uncertaintyView(std::string_view label);
    // MG-2725: checks every uncertain attempt of the session against stored proof, in one write transaction; sends
    // nothing; idempotent; only uncertain attempts change. A linked request-journal receipt (journal attempt completed)
    // -> completed with the journal usage (unknown cost: charged at the reservation); a linked journal attempt still at
    // intent (never dispatched) -> failed_unsent (charge released); anything else is held. One budget.attempt_reconciled
    // event per change (actor system, invoked_by the caller). Errors: ws.budget.no_session, ws.store.read_only, ws.store.*.
    Result<VerifyReport> verifyUncertain(std::string_view sessionLabel, const Actor& actor);

    // Totals from stored rows; an empty role means the whole session. Errors: ws.budget.no_session.
    Result<BudgetUsage> usage(std::string_view label, std::string_view role = {});
    Result<std::vector<ProviderAttemptRecord>> attempts(std::string_view label);
    Result<std::optional<ProviderBudgetRecord>> sessionBudget(std::string_view label);
    Result<std::vector<ProviderBudgetRecord>> roleBudgets(std::string_view label);

private:
    UtcTime now() const;
    WorkspaceStore* store_;
    IdGenerator* ids_;
    Clock clock_;
};

// Where the ledger runs for a provider decorator.
class ProviderBudgetPort {
public:
    virtual ~ProviderBudgetPort() = default;
    virtual Result<ProviderAttemptRecord> reserve(const ReservationRequest& request) = 0;
    virtual Result<ProviderAttemptRecord> markDispatched(const ProviderAttemptId& id) = 0;
    virtual Result<ProviderAttemptRecord> settle(const ProviderAttemptId& id, const Settlement& settlement) = 0;
};

// Runs the ledger on the caller's thread over a caller-owned store (single-threaded hosts, tests).
class DirectBudgetPort final : public ProviderBudgetPort {
public:
    explicit DirectBudgetPort(WorkspaceStore& store, IdGenerator& ids = processIdGenerator()) : ledger_(store, ids) {}
    Result<ProviderAttemptRecord> reserve(const ReservationRequest& request) override { return ledger_.reserve(request); }
    Result<ProviderAttemptRecord> markDispatched(const ProviderAttemptId& id) override { return ledger_.markDispatched(id); }
    Result<ProviderAttemptRecord> settle(const ProviderAttemptId& id, const Settlement& s) override { return ledger_.settle(id, s); }

private:
    ProviderBudgetLedger ledger_;
};

// Runs every call as a job of the workspace's writer queue and waits for it (the studio path: persistence through
// the single writer). Must not be called from a writer-queue job (it would wait for itself). The queue must outlive it.
class QueuedBudgetPort final : public ProviderBudgetPort {
public:
    explicit QueuedBudgetPort(WriterQueue& queue) : queue_(queue) {}
    Result<ProviderAttemptRecord> reserve(const ReservationRequest& request) override;
    Result<ProviderAttemptRecord> markDispatched(const ProviderAttemptId& id) override;
    Result<ProviderAttemptRecord> settle(const ProviderAttemptId& id, const Settlement& settlement) override;

private:
    WriterQueue& queue_;
};

// MG-833 (RP-178 F5-05/F5-06): runs the ledger over a connection that `open` returns for each call, on the calling
// thread (a studio worker gets its own connection; nothing is cached or shared across threads; calls are serialised).
// Before the first reservation the session budget `sessionLabel` is opened with `limits` (record only when all 0; an
// existing budget keeps its limits). An open or write failure is returned as is: PersistentBudgetProvider then refuses
// the request before anything is sent (budget.persistent_unavailable) or, after sending, leaves the attempt dispatched
// for recovery as uncertain.
class OpenOnUseBudgetPort final : public ProviderBudgetPort {
public:
    using StoreOpener = std::function<Result<std::shared_ptr<WorkspaceStore>>()>;  // a new or shared connection per call
    OpenOnUseBudgetPort(StoreOpener open, std::string sessionLabel, BudgetLimitValues limits = {});
    Result<ProviderAttemptRecord> reserve(const ReservationRequest& request) override;
    Result<ProviderAttemptRecord> markDispatched(const ProviderAttemptId& id) override;
    Result<ProviderAttemptRecord> settle(const ProviderAttemptId& id, const Settlement& settlement) override;
    const std::string& sessionLabel() const { return label_; }

private:
    template <class F>
    Result<ProviderAttemptRecord> withLedger(F&& f);
    std::mutex m_;
    StoreOpener open_;
    std::string label_;
    BudgetLimitValues limits_;
    bool sessionOpened_ = false;
};

struct BudgetBinding {
    std::string sessionLabel;
    std::string role;
    std::string providerProfile;
    std::string defaultModel;  // used for pricing and the attempt label when the request names no model
    std::optional<SongSpan> span;  // MG-4650: copied into every reservation this binding makes
    // FR-014 (ruling 480): read again before every reservation (two windows or programs may start a new count); its answer
    // fills span->countFrom, its error span->countFromError.
    std::function<Result<std::optional<UtcTime>>()> countFrom;
};

// MG-1134 (FR-030): an attempt that was sent but whose settlement could not be recorded.
struct UnsettledAttempt {
    ProviderAttemptId id;
    std::string code;  // the error code of the last try
};

// ModelProvider decorator: reserve -> mark dispatched -> forward -> settle. MG-833: the attempt's role is the request's
// role (StructuredRequest::role) when that is a valid 1..32 label, else the binding's role. The inner provider is called only after
// both the reservation and the dispatch mark committed. Refusals: budget.persistent_refused (LimitExceeded, not
// retryable; nothing sent) and budget.persistent_unavailable (PolicyRefused; the ledger could not be written; nothing
// sent). A settle failure leaves the attempt dispatched at its worst case (recovered as uncertain later) and does not
// alter the answer; the layer remembers the attempt, tries the settlement again before the next send and refuses that
// send with budget.persistent_unsettled (PolicyRefused; nothing sent) while it still fails (MG-1134 FR-030).
class PersistentBudgetProvider : public mg::ai::ModelProvider {
public:
    PersistentBudgetProvider(mg::ai::ModelProvider& inner, ProviderBudgetPort& port, BudgetBinding binding,
                             mg::ai::PriceTable prices = {});
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    mg::ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    mg::ai::StructuredResponse send(const mg::ai::StructuredRequest& req) override;  // never throws
    void cancel() override { inner_.cancel(); }
    void resetCancel() override { inner_.resetCancel(); }  // MG-832
    bool sharesTrackNames() const override { return inner_.sharesTrackNames(); }
    const std::optional<ProviderAttemptId>& lastAttempt() const { return last_; }
    // MG-4969: as BudgetedProvider::expectNamedModel; an answer without a name then keeps its reservation.
    void expectNamedModel(bool named) { expectName_ = named; }
    // MG-1134: the attempt whose cost is not recorded yet; empty when every attempt of this layer is settled.
    const std::optional<UnsettledAttempt>& unsettledAttempt() const { return unsettled_; }
    // Tries the remembered settlement again (never the request). Ok when nothing is left to settle, else
    // budget.persistent_unsettled with a sentence that names the attempt and the way out. An attempt that was settled in
    // the meantime, for example by a recovery, counts as done: the ledger never changes a settled attempt.
    Status settlePending();
    const BudgetBinding& binding() const { return binding_; }
    // MG-494: the worst-case reservation this layer would make for `req` (same binding, prices and estimate).
    ReservationRequest reservationFor(const mg::ai::StructuredRequest& req) const;
    // MG-494: the next send uses this attempt, reserved beforehand (and linked by the request journal), instead of
    // reserving again; single use, cleared by that send. The send refuses before anything is sent when the attempt is
    // not reserved (budget.adopt_state) or belongs to another role or provider profile (budget.adopt_binding; the
    // attempt is then released). Arming performs no I/O.
    Status adoptReservation(const ProviderAttemptId& id);

private:
    mg::ai::StructuredResponse forward(const mg::ai::StructuredRequest& req, const ProviderAttemptId& attempt, const std::string& model);
    mg::ai::ModelProvider& inner_;
    ProviderBudgetPort& port_;
    BudgetBinding binding_;
    mg::ai::PriceTable prices_;
    std::optional<ProviderAttemptId> last_;
    std::optional<ProviderAttemptId> adopted_;
    std::optional<UnsettledAttempt> unsettled_;
    Settlement unsettledSettlement_;
    bool expectName_ = false;  // MG-4969; also set by the first answer that names its model
};

// MG-494: a request journal intent whose money is held by a ledger attempt reserved just before (migration 0006 link):
// reserve through `port`, then record `intent` with providerAttempt = that reservation and no reservation of its own.
// When the journal refuses the intent the reservation is released (failed_unsent, no charge) and the journal error is
// returned. A crash between the two leaves an open reservation that ledger recovery charges conservatively.
struct LinkedIntent {
    ProviderAttemptRecord reservation;
    Intent intent;
};
Result<LinkedIntent> recordLinkedIntent(RequestJournal& journal, ProviderBudgetPort& port, const ReservationRequest& reservation,
                                        IntentInput intent);

// Micro-units for a cost estimate: ceil for reservations (worst case), nearest for reported usage. nullopt = unknown.
std::optional<std::int64_t> costToMicros(const mg::ai::CostEstimate& c, bool roundUp);

}  // namespace mg::ws
