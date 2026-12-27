#pragma once
// Retry policy (MG-372). Contract: specs/372-mg-372-retry-policy/contracts/retry-policy.md; rules:
// specs/372-mg-372-retry-policy/data-model.md; decision basis: autocreator.md sections 5 and 6 ("explicit retry
// authorization, no hidden duplicate charges"; a crash or ambiguous outcome around dispatch is uncertain).
// - classifyFailure: every provider failure has exactly one class. Transient (only an unresolvable host name before
//   sending: proven unsent) may be retried automatically a bounded number of times; ambiguous (500/502/503, 408, client
//   timeouts, 504, network errors after the dispatch mark, streams that ended early: the request may have been processed)
//   is never resent automatically and goes to the MG-341 decision of the person (owner rule 2026-12-03); paused
//   (429, spend limits, 529; the single MG-493 rule) waits for the person's MG-493 choice; everything else is permanent;
//   cancellation stops.
// - RetryPolicy records each failure and its decision durably before anything else, and every retry is a NEW attempt
//   with its own id, reservation and journal intent linked to its predecessor (request_journal.retry_of). Attempt
//   numbers come from those links; a chain never forks and never exceeds the hard maximum.
// - Nothing here sends or waits: a granted retry is dispatched by the caller through the journal's dispatch mark.
// Part of mg_core: no Qt, no network.
#include <functional>
#include <optional>
#include <stop_token>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/failover_policy.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/request_journal.h"

namespace mg::ws {

enum class FailureClass { Transient, Ambiguous, Paused, Permanent, Cancelled };
std::string_view failureClassName(FailureClass c);  // transient | ambiguous | paused | permanent | cancelled

struct FailureClassification {
    FailureClass cls = FailureClass::Permanent;
    bool provenUnsent = false;  // nothing can have reached the provider: the attempt costs nothing
    bool incomplete = false;    // a response started and ended early (recorded response_incomplete)
    std::optional<mg::ai::PauseReason> pauseReason;  // Paused only
};
FailureClassification classifyFailure(const mg::ai::ProviderFailure& f);

enum class RetryAction { RetryNow, AskPerson, Pause, Fail, Stop, Exhausted, BudgetRefused };
// retry_now | ask_person | pause | fail | stop | exhausted | budget_refused
std::string_view retryActionName(RetryAction a);

inline constexpr int kDefaultAutomaticAttempts = 3;  // one try plus two automatic retries
inline constexpr int kDefaultMaxAttempts = 6;        // every attempt of a chain, explicit retries included
inline constexpr int kMaxAttemptsLimit = 10;

struct RetryLimits {
    int automaticAttempts = kDefaultAutomaticAttempts;
    int maxAttempts = kDefaultMaxAttempts;
};
// 1 <= automaticAttempts <= maxAttempts <= kMaxAttemptsLimit, else ws.retry.limits.
Status validateRetryLimits(const RetryLimits& limits);
// Pure decision for a failure of attempt number `attemptNumber` (1-based). Never BudgetRefused.
RetryAction decideRetryAction(FailureClass cls, int attemptNumber, const RetryLimits& limits);

// What the successor intent carries.
struct RetryRequest {
    std::string requestDigest;  // 64 lowercase hex (journal rule)
    std::int64_t reserveMicros = 0;
    std::optional<std::int64_t> budgetLimitMicros;
    bool billable = true;
    // MG-494: a freshly reserved MG-485 ledger attempt that holds the successor's money (reserveMicros must then be 0):
    // the successor intent links it and is charged once across the journal and ledger views.
    std::optional<ProviderAttemptId> providerAttempt;
};

struct RetryStep {
    AttemptId attempt;
    int attemptNumber = 1;
    FailureClassification classification;
    RetryAction action = RetryAction::Fail;
    std::optional<AttemptId> retryAttempt;          // RetryNow only: the recorded successor intent
    std::optional<mg::ai::FailoverDecision> pause;  // Pause only: MG-493 reason and choices (retry-after shown only)
    std::string explanation;                        // fixed text; never a prompt, response, key or path
};

class RetryPolicy {
public:
    explicit RetryPolicy(RequestJournal& journal, RetryLimits limits = {});

    const RetryLimits& limits() const { return limits_; }
    // MG-359/370/371 integration: when the task belongs to a session whose lifecycle owns tasks.status (with its
    // replayable transition history), the policy leaves the task row alone (and passes ResolveOptions::keepTaskStatus
    // to MG-341 resolutions); the session moves the task itself from the returned step.
    void setKeepTaskStatus(bool keep) { keepTaskStatus_ = keep; }
    bool keepTaskStatus() const { return keepTaskStatus_; }
    // The chain ending at `attempt`, oldest first. Errors: ws.retry.not_found, ws.retry.chain (longer than the limit
    // or cyclic), ws.store.*.
    Result<std::vector<AttemptId>> chain(const AttemptId& attempt);
    Result<int> attemptNumber(const AttemptId& attempt);

    // Records the failure of a dispatched attempt and the decision in one transaction (attempt failed / uncertain /
    // cancelled, response state, usage - known zero when proven unsent -, task status, attempt.retry_decision event),
    // then, for RetryNow only, the successor intent through RequestJournal::recordIntent (retry_of = attempt). A
    // refused successor (budget, persistence) becomes BudgetRefused with the task failed and an attempt.retry_refused
    // event. Errors: ws.retry.limits, ws.retry.state (not dispatched), ws.retry.not_found, ws.journal.invalid,
    // ws.service.read_only, ws.store.*.
    Result<RetryStep> onFailure(const AttemptId& attempt, const mg::ai::ProviderFailure& failure, const Usage& usage,
                                const RetryRequest& next);

    // The person's explicit retry of the latest attempt of its chain. Failed attempts get a new linked intent;
    // uncertain and response-incomplete ones go through the MG-341 RequestJournal::resolve(Retry) (billable needs
    // `acknowledgePossibleDuplicateCharge`). Errors: ws.retry.not_permitted (not a person), ws.retry.fork (not the
    // latest attempt), ws.retry.exhausted (hard maximum), ws.retry.state, ws.journal.confirmation, ws.journal.budget,
    // ws.journal.*, ws.store.*.
    Result<AttemptId> explicitRetry(const AttemptId& attempt, const Actor& actor, const RetryRequest& next,
                                    bool acknowledgePossibleDuplicateCharge = false);

    // After the person chose MG-493 wait-and-retry: links a journal intent to the new reserved provider-ledger attempt
    // (no own reservation, charged once) with retry_of = the paused attempt. Errors as explicitRetry, plus the journal's
    // provider-link errors (ws.journal.state when the ledger attempt is not freshly reserved).
    Result<AttemptId> retryAfterPause(const AttemptId& paused, const ProviderAttemptId& ledgerAttempt, const Actor& actor,
                                      const std::string& requestDigest);

    RequestJournal& journal() { return *journal_; }

private:
    Status checkRetryable(const AttemptId& attempt, const Actor& actor, int* number);
    RequestJournal* journal_;
    RetryLimits limits_;
    bool keepTaskStatus_ = false;
};

struct RetryRun {
    std::vector<AttemptId> attempts;  // every recorded attempt of the chain, in order
    std::vector<RetryStep> steps;     // one per failure
    std::optional<mg::ai::StructuredResponse> response;  // success only; the caller records the receipt
    std::optional<AttemptId> succeeded;
    int requestsSent = 0;  // provider.send calls
    // A granted retry was not dispatched: admission refused or cancellation requested. MG-4314: or the first request's text is
    // too long (privacy.text_too_long): then nothing was recorded, reserved or sent.
    std::optional<Error> stoppedBy;
};

struct RetryRunOptions {
    // Checked before every dispatch (e.g. MG-370 PauseControl::admitTask): a refusal stops the run; the recorded intent
    // stays never-sent for the person (MG-370 pause abandons such requests itself).
    std::function<Status()> admit;
    // MG-371 cancellation: once stop is requested no further request is dispatched (code orch.retry.cancelled).
    std::optional<std::stop_token> stop;
    // MG-494: one charge per attempt across both views when the provider is a factory chain with a workspace budget.
    // Every attempt of the run (first and automatic retries) reserves its ledger attempt through `port`, its journal
    // intent links that reservation (first.reserveMicros must be 0) and `adopt` hands the reservation to the chain's
    // persistent budget layer immediately before the send, so the chain never reserves a second time. A successor
    // reservation that is not used (no retry granted) is released at no charge. The chain must be built with
    // RetryOwner::DurablePolicy so it makes no automatic retries of its own.
    struct LedgerLink {
        ProviderBudgetPort* port = nullptr;
        ReservationRequest reservation;
        std::function<Status(const ProviderAttemptId&)> adopt;
    };
    std::optional<LedgerLink> ledger;
};
// The caller-side loop: record `first` -> dispatch (one send per permit) -> on failure onFailure; repeats only for
// RetryNow, reusing first's digest/reservation/limit/billable for every successor. Never sleeps. Errors: journal and
// policy errors that prevent recording (the run stops; what was recorded stays recorded).
Result<RetryRun> runWithRetryPolicy(RetryPolicy& policy, mg::ai::ModelProvider& provider, const mg::ai::StructuredRequest& request,
                                    const IntentInput& first, const RetryRunOptions& options = {});

}  // namespace mg::ws
