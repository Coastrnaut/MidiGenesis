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
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

class WriterQueue;

inline constexpr std::int64_t kMaxReservedTokens = 1'000'000'000'000;   // per attempt and per limit
inline constexpr std::int64_t kMaxCostMicros = 1'000'000'000'000'000;   // per attempt and per limit

struct ReservationRequest {
    std::string sessionLabel;     // the session budget to charge (must exist)
    std::string role;             // 1..32; charged to its role budget too when one exists
    std::string providerProfile;  // opaque MG-483 profile id, 1..64
    std::string model;            // label, <= 128 bytes
    std::int64_t inputTokens = 0;  // worst case
    std::int64_t outputTokens = 0;
    std::optional<std::int64_t> costMicros;  // worst case; nullopt = unknown (refused under a cost limit)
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
    // reserved -> dispatched. Errors: ws.budget.attempt, ws.budget.state.
    Result<ProviderAttemptRecord> markDispatched(const ProviderAttemptId& id);
    // Final state. Errors: ws.budget.attempt, ws.budget.state (already settled), ws.budget.usage, ws.budget.text.
    Result<ProviderAttemptRecord> settle(const ProviderAttemptId& id, const Settlement& settlement);
    // Every reserved/dispatched attempt -> uncertain (charged at its reservation). Returns the count. Sends nothing.
    Result<int> recoverInterrupted();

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

struct BudgetBinding {
    std::string sessionLabel;
    std::string role;
    std::string providerProfile;
    std::string defaultModel;  // used for pricing and the attempt label when the request names no model
};

// ModelProvider decorator: reserve -> mark dispatched -> forward -> settle. The inner provider is called only after
// both the reservation and the dispatch mark committed. Refusals: budget.persistent_refused (LimitExceeded, not
// retryable; nothing sent) and budget.persistent_unavailable (PolicyRefused; the ledger could not be written; nothing
// sent). A settle failure leaves the attempt dispatched (recovered as uncertain later) and does not alter the answer.
class PersistentBudgetProvider : public mg::ai::ModelProvider {
public:
    PersistentBudgetProvider(mg::ai::ModelProvider& inner, ProviderBudgetPort& port, BudgetBinding binding,
                             mg::ai::PriceTable prices = {});
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    mg::ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    mg::ai::StructuredResponse send(const mg::ai::StructuredRequest& req) override;  // never throws
    void cancel() override { inner_.cancel(); }
    const std::optional<ProviderAttemptId>& lastAttempt() const { return last_; }
    const BudgetBinding& binding() const { return binding_; }

private:
    mg::ai::ModelProvider& inner_;
    ProviderBudgetPort& port_;
    BudgetBinding binding_;
    mg::ai::PriceTable prices_;
    std::optional<ProviderAttemptId> last_;
};

// Micro-units for a cost estimate: ceil for reservations (worst case), nearest for reported usage. nullopt = unknown.
std::optional<std::int64_t> costToMicros(const mg::ai::CostEstimate& c, bool roundUp);

}  // namespace mg::ws
