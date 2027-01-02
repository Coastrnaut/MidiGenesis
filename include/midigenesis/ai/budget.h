#pragma once
// Cost and rate budget (MG-176). Pure C++20 in the composition core: no Qt, no network, no I/O. A decorator over
// any MG-167 ModelProvider that checks every attempt against per-session limits *before* it is sent (worst case:
// one more request, an upper estimate of the input, the request's maximum output, their user-priced cost and the
// elapsed time), asks an explicit approver for anything over a cap (fail closed without one), records every
// attempt in a ledger and retries a retryable rate limit a bounded number of times, each retry being a full,
// budget-checked and recorded attempt. Prices are entered by the user; no prices or model ids are shipped and a
// missing price is labeled "unknown", never zero.
#include <atomic>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/resilience.h"
#include "midigenesis/ai/spend_record.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::ai {

// ---------------- prices and cost estimates ----------------
struct ModelPrice {
    std::string model;                         // exact model id as entered by the user
    std::optional<double> inputPerMTok;        // per million tokens, finite and >= 0
    std::optional<double> outputPerMTok;
    std::optional<double> cacheWritePerMTok;   // needed only when the usage has cache-creation tokens
    std::optional<double> cacheReadPerMTok;    // needed only when the usage has cache-read tokens
    std::string currency = "USD";              // label only; no conversion
    // MG-4842 (ruling 610): the price holds up to this many prompt tokens, cached input included; 0 = any size. Above it the
    // model has a second, higher price that this row can't hold. It comes from the configured table, never from a model id in code.
    std::int64_t maxPromptTokens = 0;
};

class PriceTable {
public:
    Result<bool> set(ModelPrice p);  // budget.price_invalid on an empty model id or a negative/non-finite price
    std::optional<ModelPrice> find(const std::string& model) const;  // exact match
    bool empty() const { return prices_.empty(); }
    const std::map<std::string, ModelPrice>& all() const { return prices_; }

private:
    std::map<std::string, ModelPrice> prices_;
};

struct CostEstimate {
    bool known = false;
    double amount = 0;
    std::string currency;
    std::string reason;  // why unknown, or how the estimate was made
};
// The cost of one request (never of a total). MG-4842: above its row's maxPromptTokens (kHaikuPromptLimit for Claude Haiku 5.5), cached input
// included, a model has a second, higher price that one price row can't hold; the cost is then unknown with kLongPromptReason.
// https://platform.claude.com/docs/en/about-claude/pricing, read 2026-12-25 (USD per million tokens in, 5-minute cache write, cache read, out):
// 0.10, 0.125, 0.01, 0.50 up to the limit; 0.50, 0.625, 0.05, 2.50 for the whole request above it.
CostEstimate estimateCost(const TokenUsage& u, const PriceTable& prices, const std::string& model);
// What the counts of an answer are booked with, so that never less is booked than they cost. As estimateCost, but a prompt above the row's
// limit is known: five times the stored price, the step between the two prices above. The reason stays kLongPromptReason.
CostEstimate bookedCostOf(const TokenUsage& u, const PriceTable& prices, const std::string& model);
inline constexpr std::int64_t kHaikuPromptLimit = 100000;
inline constexpr const char* kLongPromptReason = "Claude Haiku 5.5 costs more above 100,000 prompt tokens, and only one price is stored";
// MG-4969: the model whose price an answer costs: the one that answered. `asked` when the answer names no model, or names the asked
// one with its date behind it (claude-x-20261201) and that dated name has no price of its own.
std::string billedModel(const PriceTable& prices, const std::string& asked, const std::string& served);
std::string formatCost(const CostEstimate& c);  // "0.033000 USD (estimate from user prices)" | "unknown (<reason>)"

// Input-token estimate before sending: ceil(chars / 2) + 16 per turn, system prompt, tool definitions and output schema
// included. A labeled estimate from a character heuristic, not a provider count and not a guaranteed bound (RP-179
// C12-R1): the recorded MG-286 Claude requests reported up to about 20 % more input tokens than this estimate
// (core.budget_estimate_vs_recorded). The name is kept for compatibility.
std::int64_t estimateInputTokensUpperBound(const StructuredRequest& req);

// RP-179 C12-R1: what the preflight admits a request on. Every number is an estimate made before sending: the input
// side from estimateInputTokensUpperBound, the output side from the request's max_tokens, the cost from the person's
// prices. Recorded spend comes later from the usage the provider reports (or, when none is reported, from this
// estimate, labelled so). `providerCount` is always false here.
inline constexpr const char* kPreflightEstimateLabel =
    "preflight estimate (input tokens from a character heuristic, not a provider count; cost from your prices); "
    "recorded spend uses the provider's reported usage";
// Documented tolerance of the input estimate against provider-reported input tokens: |reported / estimate - 1| <= 0.25.
// Requests outside it are reported as deviations (core.budget_estimate_vs_recorded).
inline constexpr double kPreflightInputTolerance = 0.25;
struct PreflightEstimate {
    std::int64_t inputTokens = 0;   // estimate, not a provider count
    std::int64_t outputTokens = 0;  // the request's max_tokens (0 when unset)
    CostEstimate cost;              // from the person's prices; unknown without a complete price
    bool providerCount = false;
    std::string label = kPreflightEstimateLabel;
};
PreflightEstimate preflightEstimate(const StructuredRequest& req, const PriceTable& prices, const std::string& model);
// MG-5240: the worst case of a request whose answer gave no complete usage (`counts` holds what could be read; 0 = no good count).
// A count above its part of `worst` takes that part's place, and the cost is never below `worst`. It is still an estimate.
PreflightEstimate worstCaseWith(PreflightEstimate worst, const TokenUsage& counts, const PriceTable& prices, const std::string& model);

// MG-5268: the worst case of an answer without a full usage, for the studio's limits: the higher of the sums at the prices of the model
// asked for and of the one that answered (`served`; empty when the answer named none). Never below `held`. When the answering model has
// no known price, the sum at the asked price stays and `priceUnknown` is set. Contract: specs/5268-mg-5268-unusable-answer-higher-price.
struct AnswerWorstCase {
    PreflightEstimate estimate;
    std::string model;          // whose price counts
    bool higher = false;        // that of the model that answered
    bool priceUnknown = false;  // another model answered, without a known price
};
AnswerWorstCase worstCaseOfAnswer(const PreflightEstimate& held, const TokenUsage& counts, const PriceTable& prices, const std::string& asked,
                                  const std::string& served);
// The reason beside such an amount; `before` is the reason of the estimate.
std::string worstCaseReason(const AnswerWorstCase& worst, const std::string& served, const std::string& before);

// MG-5239 FR-001: what is booked for an answer, or for an error that isn't free, when `asked` was asked for and reserved with `reserved`.
// `served` is the name that the answer gave; `nameMissing` says that it should have given one. Whoever calls this has already asked
// whether the request was refused for free or never sent.
//  - All counts, known price: the usage at that price.
//  - All counts, no known price: the reservation, or the usage at the highest known price when that is more.
//  - Otherwise the worst case with the counts that could be read, at the higher price of the two models (at the highest known price
//    when the answering model has none).
struct AnswerBooking {
    CostEstimate cost;          // unknown only when the reservation had no known cost and nothing else is known
    bool priceUnknown = false;  // no known price for the model that answered, or no name
    bool dearer = false;        // another model answered, and one of its prices at least is higher than the asked model's
};
AnswerBooking bookAnswer(const PreflightEstimate& reserved, const TokenUsage& usage, const PriceTable& prices, const std::string& asked,
                         const std::string& served, bool nameMissing);

// RP-179 C12-R1: admission of a billable request without a configured price. A request is billable when it goes to a
// real (non-mock) provider at a destination other than this machine. When no complete price (input and output) is
// configured for its model, the preflight cost cannot be estimated, so the request is refused before anything is sent
// with kPriceMissingCode unless the person recorded an explicit approval to send without a price (never automatic and
// never taken from an over-cap approver). An approved attempt is marked approvedUnpriced in the ledger and its cost
// stays "unknown", never zero. Default: not billable (core callers opt in; the shared provider factory sets it).
inline constexpr const char* kPriceMissingCode = "budget.price_missing";
// MG-2353: under a cost, output-token or total-token cap the worst case includes the request's maximum output, so a
// request without a positive max_tokens cannot be bounded and is refused before sending with this code (invalid
// request; the over-cap approver is not asked and no cap hit is counted). Without those caps nothing changes.
inline constexpr const char* kMaxTokensMissingCode = "budget.max_tokens_missing";
struct UnpricedAdmission {
    bool billable = false;
    bool approvedByPerson = false;
};

// ---------------- limits ----------------
struct BudgetLimits {
    int maxRequests = 0;               // 0 = unlimited (applies to every dimension below except the retry fields)
    std::int64_t maxInputTokens = 0;   // input + cache creation + cache read
    std::int64_t maxOutputTokens = 0;
    std::int64_t maxTotalTokens = 0;   // input side + output
    double maxCost = 0;                // in the price currency; needs known prices
    std::int64_t maxDurationMs = 0;    // from construction of the budgeted provider
    int maxRateLimitRetries = 2;       // 0..5
    int maxRetryWaitMs = 60000;        // 0..3 600 000; a longer retry-after is not waited for
    int requestsPerMinute = 0;         // local pace; 0 = off
    // MG-1369: wait before a send as long as the rate-limit headers of the last answer say, and stop at a 429 after one send
    // (whatever maxRateLimitRetries says). Off by default.
    bool paceFromHeaders = false;
    // MG-4379: the person's limits that were lost or cannot be read, in plain words ("the cost limit"); empty = all are known.
    // While it is not empty a paid request is refused with kLimitsUnconfirmedCode before it is sent: an unknown limit is never
    // "no limit". The provider factory clears it for a destination that is not paid per request.
    std::string unconfirmed;
    // MG-4650 (ruling 483): non-empty when the song is open read-only in this window: a request that would send it to a model paid
    // per request is refused with kSongReadOnlyCode and this sentence before anything is held. The provider factory clears it for a
    // destination that is not paid per request (a model on this computer, the Claude Code subscription).
    std::string songReadOnly;
    // MG-4735: where the person set each limit, in plain words. With a place a refusal reads as limitReachedText.
    std::string requestsPlace, totalTokensPlace, costPlace;
};
inline constexpr const char* kLimitsUnconfirmedCode = "budget.limits_unconfirmed";
inline constexpr const char* kSongReadOnlyCode = "budget.song_read_only";  // MG-4650 (ruling 483)
std::string songReadOnlyText();  // the sentence for BudgetLimits::songReadOnly: why nothing was sent, and the way out
// MG-4650 (finding 8): the text with the path of the song count file replaced by "song-limit-count.txt beside the studio settings",
// for every text that is kept with the song (the path holds the person's user name).
std::string withoutCountFilePath(const std::string& text);
// MG-4735: BudgetLimits::unconfirmed when the parameters page cannot be read.
// MG-4735: OverCapRequest::reason when a cost limit cannot be checked.
inline constexpr const char* kThisCostUnknown = "cost unknown: this model has no price";
inline constexpr const char* kOpenBatchCostUnknown = "cost unknown: an open batch has no price";
inline constexpr const char* kEarlierCostUnknown = "cost unknown: earlier attempts in this session have no price";
inline constexpr const char* kBatchStillOpen = "a batch that is still open";
inline constexpr const char* kParametersUnreadable = "the limits in AI settings (Provider parameters)";
std::string limitsUnconfirmedText(const std::string& unconfirmed);  // for the person: which limits, and how to confirm them
Result<bool> validateLimits(const BudgetLimits& l);  // budget.invalid_limits
// MG-833: the stricter of two limit sets, per dimension: 0 means unlimited, so the stricter of 0 and n is n; otherwise
// the smaller value. Retry and pace fields (maxRateLimitRetries, maxRetryWaitMs, requestsPerMinute) take the stricter
// value the same way (retries: the smaller count; pace: 0 = off, else the smaller rate).
BudgetLimits stricterLimits(const BudgetLimits& a, const BudgetLimits& b);

enum class BudgetDimension { Requests, InputTokens, OutputTokens, TotalTokens, Cost, Duration, Pace };
std::string budgetDimensionName(BudgetDimension d);  // requests | input_tokens | output_tokens | total_tokens | cost | duration | pace

// What the approver is shown for one crossed dimension of one attempt.
struct OverCapRequest {
    BudgetDimension dimension = BudgetDimension::Requests;
    double limit = 0;
    double used = 0;
    double worstCase = 0;  // this attempt's worst-case contribution
    int retryIndex = 0;
    std::string reason;
};
// Returns true to allow this one attempt. An empty approver means "never" (fail closed).
using OverCapApprover = std::function<bool(const OverCapRequest&)>;

// MG-4822: the wait a provider asked for with a rate limit is longer than the connection's longest retry wait: refused before sending
// (kind LimitExceeded; retryAfterMs = what is left of the wait).
inline constexpr const char* kRateLimitWaitCode = "budget.rate_limit_wait";
// MG-1369: with paceFromHeaders, the headers ask for a longer wait than the policy or the session allows (nothing sent).
inline constexpr const char* kPaceHeaderCode = "budget.pace_header";

// ---------------- clock ----------------
class BudgetClock {
public:
    virtual ~BudgetClock() = default;
    virtual std::int64_t nowMs() = 0;
    // Waits up to ms; returns false (promptly) once `cancel` becomes true.
    virtual bool sleepMs(std::int64_t ms, const std::atomic<bool>& cancel) = 0;
};
BudgetClock& steadyBudgetClock();  // std::chrono::steady_clock, 10 ms cancellation slices

// ---------------- ledger ----------------
struct AttemptRecord {
    int sequence = 0;        // 1-based over the session
    int retryIndex = 0;      // 0 = first try of a call
    bool sent = false;       // handed to the provider (counts as a request)
    std::string model;
    TokenUsage usage;        // as reported
    bool usageReported = false;
    std::int64_t chargedInput = 0;   // added to the totals (reported, worst case, or 0)
    std::int64_t chargedOutput = 0;
    CostEstimate cost;
    bool approvedOverCap = false;
    bool approvedUnpriced = false;  // RP-179 C12-R1: sent without a configured price on the person's recorded approval
    std::string failureCode;  // empty on success
    std::int64_t waitBeforeMs = 0;  // pace or retry wait before this attempt
    // MG-1369: with paceFromHeaders, the part of waitBeforeMs that was pacing and what asked for it ("requests", "tokens", "local",
    // joined by "+"), or "none(...)" when the provider's limits could not be followed; empty when there was nothing to wait for.
    std::int64_t paceWaitMs = 0;
    std::string paceSource;
    std::string account;      // key-file account e-mail the attempt used (MG-169 amendment); empty otherwise
    // MG-2648: cancelled after it was handed to the provider (sent, failed with FailureKind::Cancelled). Charged as
    // any sent attempt; a cancel before sending is not a late cancel.
    bool lateCancel = false;
    // MG-1363: the wait the arm takes after a 429 that was not retried (the retry-after value; 0 with no header), set only
    // under RetryPolicy::holdNextAfterRateLimit. -1 = not set. Separate from waitBeforeMs (pace or retry wait).
    std::int64_t armWaitMs = -1;
    bool armWaitGiven = false;  // true: the provider named the wait (a named 0 too); false with armWaitMs 0: no header
    std::string limitText;  // MG-4735: the refusal's message when a limit stopped this attempt; not stored
};

// MG-4735: the sentence every page of the studio shows for a limit that stopped a request: which limit, its value, what is used,
// that nothing was sent and where the limit is set. `including` names what else is held ("a request that is still on its way"). "" when `limits` names no place for this limit (the command line).
// Short: the Composer session's log keeps 300 bytes a line.
std::string limitReachedText(const BudgetLimits& limits, const OverCapRequest& over, const std::string& including = {}, const std::string& currency = {});

// Per-account attribution of the ledger (key-file accounts by e-mail; "" = no key-file account).
struct AccountUsage {
    int attempts = 0;
    int requestsSent = 0;
    std::int64_t inputTokens = 0;
    std::int64_t outputTokens = 0;
    int failures = 0;
    double knownCost = 0;
    int unknownCostAttempts = 0;
};

struct BudgetTotals {
    int attempts = 0;
    int requestsSent = 0;
    std::int64_t inputTokens = 0;  // input + cache creation + cache read, as charged
    std::int64_t outputTokens = 0;
    std::int64_t cacheCreationTokens = 0;
    std::int64_t cacheReadTokens = 0;
    std::int64_t reasoningTokens = 0;  // MG-178: reported hidden reasoning tokens (already part of outputTokens)
    double knownCost = 0;
    int unknownCostAttempts = 0;  // attempts whose cost could not be estimated (the total is then a lower bound)
    std::string currency;
    int lateCancelledAttempts = 0;  // MG-2648: attempts with AttemptRecord::lateCancel
};

// MG-678 (R6-045): cap hits per call class. The call class is the request's MG-833 role label (kUnlabelledCallClass
// when empty). One hit is counted per crossed dimension of an attempt (pace waits are not cap hits); refused or
// approved by the over-cap approver. Labels and counts only.
inline constexpr const char* kUnlabelledCallClass = "unlabelled";
struct CapHitCount {
    int hits = 0;
    int refused = 0;
    int approved = 0;
};
// MG-2648: stop reasons of the sent attempts per call class: sent attempts, those stopped at the output limit
// (StopReason::MaxTokens) and those with no stop reason (StopReason::None). Events, not a quality measure.
struct StopCount {
    int sent = 0;
    int maxTokens = 0;
    int stopUnknown = 0;
};

class BudgetLedger {
public:
    const BudgetTotals& totals() const { return totals_; }
    const std::vector<AttemptRecord>& attempts() const { return attempts_; }
    std::string summary() const;  // counts and codes only; never prompt text or secrets
    void record(AttemptRecord a);
    void markArmWait(std::int64_t ms, bool given);  // MG-1363: sets armWaitMs and armWaitGiven of the last attempt (none: nothing)
    std::map<std::string, AccountUsage> perAccount() const;
    // MG-678: cap-hit counters, call class -> dimension name -> counts.
    void recordCapHit(const std::string& callClass, BudgetDimension d, bool approved);
    const std::map<std::string, std::map<std::string, CapHitCount>>& capHits() const { return capHits_; }
    Json capHitsJson() const;  // {"<class>": {"<dimension>": {"approved", "hits", "refused"}}}, sorted keys
    // MG-2648: count one sent attempt's stop reason under its call class (empty class = kUnlabelledCallClass).
    void recordStop(const std::string& callClass, StopReason r);
    const std::map<std::string, StopCount>& stopCounts() const { return stops_; }
    // {"cap_hits": capHitsJson(), "scope": {"counts": "events", "not_established": ["musical_quality"]},
    //  "stops": {"<class>": {"max_tokens", "sent", "stop_unknown"}}}, sorted keys. capHitsJson() is unchanged.
    Json countersJson() const;

private:
    BudgetTotals totals_;
    std::vector<AttemptRecord> attempts_;
    std::map<std::string, std::map<std::string, CapHitCount>> capHits_;
    std::map<std::string, StopCount> stops_;
};

// ---------------- MG-678: multi-call plan precheck against the role's share ----------------
// Before a role starts a plan of several calls, the plan's worst case (one request per call, the input estimate, the
// maximum output, their sum and the preflight cost) is compared per limited dimension with the role's share of what
// remains: ceil((limit - used) / roles) for the count dimensions, (limit - used) / roles for cost. Duration and pace
// are not prechecked (no worst case before the plan runs). Nothing is sent.
inline constexpr const char* kPlanOverShareCode = "budget.plan_over_share";
inline constexpr const char* kPlanInvalidCode = "budget.plan_invalid";
struct PlanShareLine {
    BudgetDimension dimension = BudgetDimension::Requests;
    double limit = 0;
    double used = 0;
    double remaining = 0;
    double share = 0;
    double plan = 0;
    bool over = false;
};
// MG-2648: a step allowance and a wait bound, each checked on its own beside the share.
inline constexpr const char* kPlanOverStepsCode = "budget.plan_over_steps";
inline constexpr const char* kPlanWaitOverBoundCode = "budget.plan_wait_over_bound";
inline constexpr std::int64_t kMaxPlanWaitBoundMs = 86400000;  // one day
struct PlanBounds {
    std::optional<int> stepAllowance;       // absent or 0 = no step check; < 0 -> budget.plan_invalid
    std::optional<std::int64_t> maxWaitMs;  // absent or 0 = no wait check; outside 1..kMaxPlanWaitBoundMs -> budget.plan_invalid
};
struct PlanStepLine {
    int allowance = 0;
    int calls = 0;
    int withRetries = 0;  // calls x (1 + maxRateLimitRetries): the attempts the plan may make, shown, not refused
    bool over = false;    // calls > allowance
};
struct PlanWaitLine {
    std::int64_t boundMs = 0;
    std::int64_t paceWaitMs = 0;        // (calls - 1) x ceil(60000 / requestsPerMinute); 0 when pace is off or calls <= 1
    std::int64_t retryWaitWorstMs = 0;  // calls x maxRateLimitRetries x maxRetryWaitMs
    bool over = false;                  // paceWaitMs > boundMs (refused)
    bool mayExceed = false;             // paceWaitMs + retryWaitWorstMs > boundMs (shown, not refused)
};
struct PlanPrecheck {
    int roles = 0;
    int calls = 0;
    std::vector<PlanShareLine> lines;   // limited dimensions only, in order requests, input, output, total, cost
    std::optional<PlanStepLine> steps;  // MG-2648: present when a step allowance is set
    std::optional<PlanWaitLine> wait;   // MG-2648: present when a wait bound is set
    int lateCancelled = 0;              // MG-2648: BudgetTotals::lateCancelledAttempts of the used totals
    bool bounded = false;               // MG-2648: a step allowance or a wait bound was given (0 included)
    bool admitted() const;  // no share line over, no steps.over, no wait.over
    // "" when admitted; else every failing check in order share, steps, wait, e.g. "plan over the role's share:
    // requests (share 5, plan 6); plan over the step allowance (allowance 4, plan 5); nothing was sent"
    std::string message() const;
    std::vector<std::string> failedChecks() const;  // codes in order share, steps, wait
    // MG-678 fields; when bounded also "late_cancelled" and the "steps" and "wait" lines that are present, so the JSON
    // of a precheck without bounds is the MG-678 JSON.
    Json toJson() const;
};
Result<PlanPrecheck> precheckPlanBudget(const std::vector<StructuredRequest>& plan, int rolesSharing, const BudgetLimits& limits,
                                        const BudgetTotals& used, const PriceTable& prices, const std::string& model);
// MG-2648: the same with a step allowance and a wait bound (budget.plan_invalid for a bound out of range).
Result<PlanPrecheck> precheckPlanBudget(const std::vector<StructuredRequest>& plan, int rolesSharing, const BudgetLimits& limits,
                                        const BudgetTotals& used, const PriceTable& prices, const std::string& model, const PlanBounds& bounds);
// The first failing code in order share (kPlanOverShareCode), steps, wait; the message names every failing check.
Status planPrecheckGate(const PlanPrecheck& p);

// MG-4354, MG-4735: what was used on one way since the window opened. Several providers may book into it, also at the same time:
// each looks and reserves its worst case under one lock, sends without the lock and settles afterwards.
class SpendCount {
public:
    BudgetTotals totals() const;  // booked, reserved by requests that are running, and batches
    // MG-4735: batches keep their own books (BatchSender). Holds the worst case of a batch that is about to be sent, in one
    // step with the look; returns the limit it could go past, and then holds nothing.
    std::optional<OverCapRequest> holdBatch(const BudgetLimits& limits, const BudgetTotals& worst);
    void setBatches(const BudgetTotals& used, const BudgetTotals& open);  // in place of everything held or set for batches before
    BudgetLedger booked() const;  // without batches
    std::string including() const;  // what is held of other work, for limitReachedText(); "" = nothing
    BudgetTotals totalsWithoutBatches() const;
    // MG-4650 (rulings 480, 485): the person chose Start a new count. What was booked and what finished test batches used are
    // forgotten (setBatches counts only what the batches use after it); requests that are running and open batches stay held.
    // The song's count in its ledger starts again at the same place (ProviderBudgetLedger::startNewSongCount).
    void startNewCount();

private:
    friend class BudgetedProvider;
    BudgetTotals totalsLocked() const;
    std::string includingLocked() const;
    mutable std::mutex m_;
    BudgetLedger booked_;
    BudgetTotals reserved_;
    BudgetTotals batchesUsed_, batchesOpen_;
    BudgetTotals batchesUsedBefore_;  // MG-4650 (ruling 485): what finished batches had used at the newest Start a new count
};
void addTotals(BudgetTotals& to, const BudgetTotals& more);

// ---------------- the decorator ----------------
class BudgetedProvider : public ModelProvider {
public:
    BudgetedProvider(ModelProvider& inner, BudgetLimits limits, PriceTable prices, OverCapApprover approver = {}, BudgetClock* clock = nullptr);
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    StructuredResponse send(const StructuredRequest& req) override;  // never throws
    // Thread-safe; also cancels the inner provider. MG-832 (R6-256): a cancel stops one request: the request in flight,
    // or (when none is) the next one, which is then refused with nothing sent. When that send ends the cancel is
    // consumed here and in the inner provider (resetCancel), so later requests are sent normally. Nothing is resent.
    void cancel() override;
    void resetCancel() override;
    bool sharesTrackNames() const override { return inner_.sharesTrackNames(); }
    std::int64_t waitBeforeSendMs() const override;  // MG-4822
    std::int64_t pauseBeforeNextMs() const override;
    const BudgetLedger& ledger() const { return ledger_; }
    // MG-4354: the limits are checked against this count, and every attempt is booked there too. Call before the first send.
    void shareCount(std::shared_ptr<SpendCount> count) { count_ = std::move(count); }
    const BudgetLimits& limits() const { return limits_; }
    const PriceTable& prices() const { return prices_; }
    // The model id used to price attempts whose request carries none (adapters such as Claude take the model
    // from their configuration). Fallback order: request model, this default, the last model the provider
    // reported in this session.
    void setDefaultModel(std::string model) { defaultModel_ = std::move(model); }
    // MG-4969: true when each answer of this connection names its model (the Claude API; a pinned model). An answer without a name then
    // keeps its worst case booked. Without this call the connection is expected to name its model once it has done so.
    void expectNamedModel(bool named) { expectName_ = named; }
    // MG-1369: where the readings are kept (default: this provider's own book) and the place of a request for a model, as one hash;
    // `place` is asked only with BudgetLimits::paceFromHeaders and gives "" when it isn't known, and then nothing is paced.
    void shareRateLimits(std::shared_ptr<RateLimitBook> book, std::function<std::string(const std::string& model)> place) {
        rateLimits_ = std::move(book);
        rateLimitPlace_ = std::move(place);
    }
    // MG-177: the retry policy of the single retry loop (default: rateLimitOnlyPolicy(limits) = MG-176 behaviour).
    void setRetryPolicy(RetryPolicy p) { policy_ = std::move(p); }
    // Key-file amendment: called for every attempt to attribute it to the active account (e.g. AccountPool::activeEmail).
    void setAccountLabel(std::function<std::string()> label) { accountLabel_ = std::move(label); }
    // MG-1337: called once per attempt at the end of recordResult with what it decided (request, model, retry index, answer,
    // sent, the worst case under the fixed-point tariff of the prices). It only observes: no cost, total or send changes.
    // When it returns an error, every later send of this provider is refused with spend_records.write_failed, nothing sent.
    void setSpendRecorder(SpendRecorder r) { spendRecorder_ = std::move(r); }
    // RP-179 C12-R1: see UnpricedAdmission (refusal code kPriceMissingCode).
    void setUnpricedAdmission(UnpricedAdmission a) { unpriced_ = a; }
    // MG-4765: the refusal that every request for `model` (empty: the default one) gets because it has no price. Sends nothing.
    std::optional<ProviderFailure> priceRefusal(const std::string& model = {}) const;
    // MG-4650 (ruling 483): the refusal every request of this layer gets because the song is open read-only. Sends nothing.
    std::optional<ProviderFailure> readOnlyRefusal() const;
    // MG-4650 (finding 12): asked again before every request, so a connection kept from before the song shown became read-only
    // here (no song open, or a song that could be written) is refused as well, whatever connection is used.
    void setSongReadOnlyNow(std::function<bool()> now) { readOnlyNow_ = std::move(now); }
    const UnpricedAdmission& unpricedAdmission() const { return unpriced_; }
    // MG-678: precheck a multi-call plan against this session's limits, ledger totals, prices and default model.
    Result<PlanPrecheck> precheckPlan(const std::vector<StructuredRequest>& plan, int rolesSharing) const;
    // MG-2648: with a step allowance and a wait bound (this session's pace and retry limits).
    Result<PlanPrecheck> precheckPlan(const std::vector<StructuredRequest>& plan, int rolesSharing, const PlanBounds& bounds) const;

private:
    UnpricedAdmission unpriced_;
    std::function<std::string()> accountLabel_;
    SpendRecorder spendRecorder_;     // MG-1337
    std::string spendRecordFailure_;  // MG-1337: the code of a failed record write; not empty: nothing more is sent
    std::optional<RetryPolicy> policy_;
    std::string defaultModel_;
    std::string learnedModel_;
    bool expectName_ = false;  // MG-4969
    std::string pricingModel(const StructuredRequest& req, const StructuredResponse* r) const;
    ModelProvider& inner_;
    BudgetLimits limits_;
    std::function<bool()> readOnlyNow_;  // MG-4650 (finding 12)
    PriceTable prices_;
    OverCapApprover approver_;
    BudgetClock& clock_;
    std::int64_t startMs_ = 0;
    std::atomic<bool> cancelled_{false};
    std::deque<std::int64_t> sendTimes_;
    BudgetLedger ledger_;
    std::atomic<std::int64_t> holdUntilMs_{-1};  // MG-1363: the next send waits until this clock time (-1 = no hold)
    std::atomic<std::int64_t> waitingUntilMs_{-1};  // MG-4822: set only while a send waits out that hold, or the headers' wait (MG-1369)
    std::shared_ptr<RateLimitBook> rateLimits_ = std::make_shared<RateLimitBook>();  // MG-1369
    std::function<std::string(const std::string&)> rateLimitPlace_;
    std::shared_ptr<SpendCount> count_;        // MG-4354
    std::optional<BudgetTotals> reservation_;  // of the attempt that is running, in count_

    void releaseReservationLocked();  // count_->m_ is held
    StructuredResponse sendOnce(const StructuredRequest& req);
    std::optional<ProviderFailure> preflight(const StructuredRequest& req, const std::string& model, int retryIndex, bool* approved,
                                             bool* approvedUnpriced);
    std::optional<ProviderFailure> pace(std::int64_t* waited, std::int64_t* local);
    struct Pace {
        std::int64_t untilMs = -1, waitedMs = 0;
        std::string source;
    };
    std::optional<ProviderFailure> headerPace(const StructuredRequest& req, const std::string& model, const std::string& place, Pace& p);
    void recordResult(const StructuredRequest& req, const std::string& model, int retryIndex, bool approved, std::int64_t waited,
                      const StructuredResponse& r, bool approvedUnpriced, const Pace& pace);  // no default: clang refuses Pace{} inside the class
};

// True when a failure happened before the provider could have transmitted anything (policy, consent, credential,
// validation, budget, cancellation before sending). Conservative: anything else counts as sent.
bool failedBeforeSending(const ProviderFailure& f);
// MG-3020: whether Claude Code may have run before it ended with this code. Only for a record of an older program, which holds the
// code but not whether the program ran; everything else asks ProviderFailure::requestLeft. A code of Claude Code (cli.*) that isn't
// known to come before the start counts as "may have run", also one that can come from either side; other codes answer false.
bool cliEndedAfterStart(const std::string& code);
// MG-4765: the model could not be asked or refused to work at all (no price, no key, not offered, a limit, no connection), so there
// is no answer of it. False for a stop by the person, for an answer that can't be used and for a text that is too long to send.
bool noAnswerFromModel(const ProviderFailure& f);
// MG-4765: of those that left: the provider refused the request itself, so it didn't work on it and nothing was charged. False: unknown.
bool refusedByProvider(const ProviderFailure& f);

// MG-1079: a request's own deadline against the run's campaign end, both as UTC milliseconds. budget.campaign_ended when
// now >= end (every dispatch stops); budget.deadline_after_end when now + requestTimeoutMs > end (the request could
// still be running after the end); ok otherwise. A negative timeout counts as 0.
Status checkDeadline(std::int64_t nowMillis, std::int64_t requestTimeoutMs, std::int64_t campaignEndMillis);

}  // namespace mg::ai
