# Contract: retry policy (`midigenesis/workspace/retry_policy.h`, namespace `mg::ws`)

```cpp
enum class FailureClass { Transient, Ambiguous, Paused, Permanent, Cancelled };
std::string_view failureClassName(FailureClass);  // transient | ambiguous | paused | permanent | cancelled
struct FailureClassification {
    FailureClass cls; bool provenUnsent; bool incomplete; std::optional<mg::ai::PauseReason> pauseReason;
};
FailureClassification classifyFailure(const mg::ai::ProviderFailure& f);

enum class RetryAction { RetryNow, AskPerson, Pause, Fail, Stop, Exhausted, BudgetRefused };
std::string_view retryActionName(RetryAction);  // retry_now | ask_person | pause | fail | stop | exhausted | budget_refused
inline constexpr int kDefaultAutomaticAttempts = 3, kDefaultMaxAttempts = 6, kMaxAttemptsLimit = 10;
struct RetryLimits { int automaticAttempts = 3; int maxAttempts = 6; };
Status validateRetryLimits(const RetryLimits&);                              // ws.retry.limits
RetryAction decideRetryAction(FailureClass, int attemptNumber, const RetryLimits&);  // pure; never BudgetRefused

struct RetryRequest {                         // the successor's intent data
    std::string requestDigest;                // 64 lowercase hex (journal rule)
    std::int64_t reserveMicros = 0;
    std::optional<std::int64_t> budgetLimitMicros;
    bool billable = true;
};
struct RetryStep {
    AttemptId attempt; int attemptNumber; FailureClassification classification; RetryAction action;
    std::optional<AttemptId> retryAttempt;               // RetryNow only
    std::optional<mg::ai::FailoverDecision> pause;       // Pause only (choices; retry-after display only)
    std::string explanation;                             // fixed text, no prompt/response/key
};
class RetryPolicy {
public:
    explicit RetryPolicy(RequestJournal& journal, RetryLimits limits = {});   // limits validated on use
    Result<std::vector<AttemptId>> chain(const AttemptId&);    // oldest first; ws.retry.not_found, ws.retry.chain
    Result<int> attemptNumber(const AttemptId&);
    // attempt must be dispatched (ws.retry.state); usage as reported. One decision transaction, then the successor
    // intent through RequestJournal::recordIntent for RetryNow (budget refusal -> BudgetRefused, task failed).
    Result<RetryStep> onFailure(const AttemptId&, const mg::ai::ProviderFailure&, const Usage&, const RetryRequest& next);
    // Person only (ws.retry.not_permitted). Errors ws.retry.fork, ws.retry.exhausted, ws.retry.state,
    // ws.journal.confirmation (billable uncertain/incomplete without acknowledgement), ws.journal.budget.
    Result<AttemptId> explicitRetry(const AttemptId&, const Actor&, const RetryRequest& next, bool acknowledgePossibleDuplicateCharge = false);
    // Person only; MG-493 wait-and-retry ledger attempt (state reserved) linked, no own reservation.
    Result<AttemptId> retryAfterPause(const AttemptId& paused, const ProviderAttemptId& ledgerAttempt, const Actor&, const std::string& requestDigest);
};

struct RetryRun {
    std::vector<AttemptId> attempts;     // in order
    std::vector<RetryStep> steps;        // one per failure
    std::optional<mg::ai::StructuredResponse> response;  // success only (caller records the receipt)
    std::optional<AttemptId> succeeded;
    int requestsSent = 0;                // provider.send calls
};
// intent -> dispatch -> send; on failure onFailure; repeats only for RetryNow. Never sleeps.
Result<RetryRun> runWithRetryPolicy(RetryPolicy&, mg::ai::ModelProvider&, const mg::ai::StructuredRequest&, const IntentInput& first);
```

Invariants: nothing is sent by the policy itself; every send consumes a dispatch permit of a recorded intent; no
attempt has two successors; no chain exceeds `maxAttempts`; paused and ambiguous never produce `RetryNow`.

Session integration (after MG-367..371): `RetryPolicy::setKeepTaskStatus(bool)` leaves `tasks.status` to the MG-359
lifecycle (also passed to `ResolveOptions::keepTaskStatus`); `runWithRetryPolicy(..., RetryRunOptions{admit, stop})`
checks MG-370 admission and the MG-371 stop token before every dispatch and reports `stoppedBy` instead of sending.
