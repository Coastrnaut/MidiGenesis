// MG-176 cost and rate budget: user-priced cost estimates, worst-case preflight with explicit over-cap approval,
// per-attempt ledger, local pace and bounded, visible rate-limit retries. Core module: no Qt, no network.
#include "midigenesis/ai/budget.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <thread>

namespace mg::ai {

namespace {
bool validPrice(const std::optional<double>& v) { return !v || (std::isfinite(*v) && *v >= 0); }

std::string fmt(double v, const char* f = "%.6f") {
    char buf[64];
    std::snprintf(buf, sizeof buf, f, v);
    return buf;
}

std::string seconds(std::int64_t ms) { return std::to_string((ms + 999) / 1000) + " s"; }

}  // namespace

// ---------------- prices ----------------
Result<bool> PriceTable::set(ModelPrice p) {
    if (p.model.empty()) return Result<bool>::fail("budget.price_invalid", "a price needs the exact model id it applies to");
    if (!validPrice(p.inputPerMTok) || !validPrice(p.outputPerMTok) || !validPrice(p.cacheWritePerMTok) || !validPrice(p.cacheReadPerMTok))
        return Result<bool>::fail("budget.price_invalid", "prices must be finite numbers >= 0 per million tokens");
    prices_[p.model] = std::move(p);
    return true;
}

std::optional<ModelPrice> PriceTable::find(const std::string& model) const {
    auto it = prices_.find(model);
    if (it == prices_.end()) return std::nullopt;
    return it->second;
}

CostEstimate estimateCost(const TokenUsage& u, const PriceTable& prices, const std::string& model) {
    CostEstimate c;
    if (model.empty()) {
        c.reason = "no model id to price";
        return c;
    }
    const auto p = prices.find(model);
    if (!p) {
        c.reason = "no price configured for model " + model;
        return c;
    }
    c.currency = p->currency;
    if (!p->inputPerMTok || !p->outputPerMTok) {
        c.reason = "incomplete price for model " + model + " (input and output prices are required)";
        return c;
    }
    if (u.cacheCreationInputTokens > 0 && !p->cacheWritePerMTok) {
        c.reason = "no cache-write price configured for model " + model;
        return c;
    }
    if (u.cacheReadInputTokens > 0 && !p->cacheReadPerMTok) {
        c.reason = "no cache-read price configured for model " + model;
        return c;
    }
    double sum = static_cast<double>(u.inputTokens) * *p->inputPerMTok + static_cast<double>(u.outputTokens) * *p->outputPerMTok;
    if (u.cacheCreationInputTokens > 0) sum += static_cast<double>(u.cacheCreationInputTokens) * *p->cacheWritePerMTok;
    if (u.cacheReadInputTokens > 0) sum += static_cast<double>(u.cacheReadInputTokens) * *p->cacheReadPerMTok;
    c.known = true;
    c.amount = sum / 1e6;
    c.reason = "estimate from user prices";
    return c;
}

std::string formatCost(const CostEstimate& c) {
    if (!c.known) return "unknown (" + c.reason + ")";
    return fmt(c.amount) + " " + (c.currency.empty() ? std::string("(no currency)") : c.currency) + " (" + c.reason + ")";
}

std::int64_t estimateInputTokensUpperBound(const StructuredRequest& req) {
    std::size_t chars = req.system.size();
    for (const auto& t : req.turns) {
        chars += t.text.size() + t.role.size();
        // Tool-loop turns: the assistant's tool calls and the tool results are sent as input too.
        for (const auto& c : t.toolCalls) chars += c.id.size() + c.name.size() + c.input.dump().size();
        for (const auto& r : t.toolResults) chars += r.toolUseId.size() + r.content.size();
    }
    for (const auto& t : req.tools) chars += t.name.size() + t.description.size() + t.inputSchema.dump().size();
    if (req.outputSchema) chars += req.outputSchema->dump().size();
    const auto turns = static_cast<std::int64_t>(req.turns.size()) + 1;  // +1 for the system/tool preamble
    return static_cast<std::int64_t>((chars + 1) / 2) + 16 * turns;
}

PreflightEstimate preflightEstimate(const StructuredRequest& req, const PriceTable& prices, const std::string& model) {
    PreflightEstimate e;
    e.inputTokens = estimateInputTokensUpperBound(req);
    e.outputTokens = req.maxTokens > 0 ? req.maxTokens : 0;
    TokenUsage worst;
    worst.inputTokens = e.inputTokens;
    worst.outputTokens = e.outputTokens;
    e.cost = estimateCost(worst, prices, model);
    if (e.cost.known) e.cost.reason = "preflight estimate from user prices and token estimates";
    return e;
}

// ---------------- limits ----------------
BudgetLimits stricterLimits(const BudgetLimits& a, const BudgetLimits& b) {
    auto lim = [](auto x, auto y) { return x <= 0 ? y : (y <= 0 ? x : std::min(x, y)); };
    BudgetLimits r;
    r.maxRequests = lim(a.maxRequests, b.maxRequests);
    r.maxInputTokens = lim(a.maxInputTokens, b.maxInputTokens);
    r.maxOutputTokens = lim(a.maxOutputTokens, b.maxOutputTokens);
    r.maxTotalTokens = lim(a.maxTotalTokens, b.maxTotalTokens);
    r.maxCost = lim(a.maxCost, b.maxCost);
    r.maxDurationMs = lim(a.maxDurationMs, b.maxDurationMs);
    r.maxRateLimitRetries = std::min(a.maxRateLimitRetries, b.maxRateLimitRetries);
    r.maxRetryWaitMs = std::min(a.maxRetryWaitMs, b.maxRetryWaitMs);
    r.requestsPerMinute = lim(a.requestsPerMinute, b.requestsPerMinute);
    return r;
}

Result<bool> validateLimits(const BudgetLimits& l) {
    auto bad = [](const std::string& m) { return Result<bool>::fail("budget.invalid_limits", m); };
    if (l.maxRequests < 0 || l.maxInputTokens < 0 || l.maxOutputTokens < 0 || l.maxTotalTokens < 0 || l.maxDurationMs < 0 || l.requestsPerMinute < 0)
        return bad("limits must be >= 0 (0 = unlimited)");
    if (!std::isfinite(l.maxCost) || l.maxCost < 0) return bad("the cost limit must be a finite number >= 0");
    if (l.maxRateLimitRetries < 0 || l.maxRateLimitRetries > 5) return bad("rate-limit retries must be 0..5");
    if (l.maxRetryWaitMs < 0 || l.maxRetryWaitMs > 3600000) return bad("the maximum retry wait must be 0..3600000 ms");
    return true;
}

std::string budgetDimensionName(BudgetDimension d) {
    switch (d) {
        case BudgetDimension::Requests: return "requests";
        case BudgetDimension::InputTokens: return "input_tokens";
        case BudgetDimension::OutputTokens: return "output_tokens";
        case BudgetDimension::TotalTokens: return "total_tokens";
        case BudgetDimension::Cost: return "cost";
        case BudgetDimension::Duration: return "duration";
        case BudgetDimension::Pace: return "pace";
    }
    return "unknown";
}

// ---------------- clock ----------------
namespace {
class SteadyBudgetClock : public BudgetClock {
public:
    std::int64_t nowMs() override {
        return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
    }
    bool sleepMs(std::int64_t ms, const std::atomic<bool>& cancel) override {
        const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
        while (!cancel.load()) {
            const auto now = std::chrono::steady_clock::now();
            if (now >= end) return true;
            std::this_thread::sleep_for(std::min<std::chrono::steady_clock::duration>(end - now, std::chrono::milliseconds(10)));
        }
        return false;
    }
};
}  // namespace

BudgetClock& steadyBudgetClock() {
    static SteadyBudgetClock c;
    return c;
}

// ---------------- ledger ----------------
void BudgetLedger::record(AttemptRecord a) {
    a.sequence = static_cast<int>(attempts_.size()) + 1;
    ++totals_.attempts;
    if (a.sent) ++totals_.requestsSent;
    totals_.inputTokens += a.chargedInput;
    totals_.outputTokens += a.chargedOutput;
    if (a.usageReported) {
        totals_.cacheCreationTokens += a.usage.cacheCreationInputTokens;
        totals_.cacheReadTokens += a.usage.cacheReadInputTokens;
        totals_.reasoningTokens += a.usage.reasoningTokens;
    }
    if (a.cost.known) {
        totals_.knownCost += a.cost.amount;
        if (!a.cost.currency.empty()) totals_.currency = a.cost.currency;
    } else {
        ++totals_.unknownCostAttempts;
    }
    attempts_.push_back(std::move(a));
}

std::map<std::string, AccountUsage> BudgetLedger::perAccount() const {
    std::map<std::string, AccountUsage> out;
    for (const auto& a : attempts_) {
        auto& u = out[a.account];
        ++u.attempts;
        if (a.sent) ++u.requestsSent;
        u.inputTokens += a.chargedInput;
        u.outputTokens += a.chargedOutput;
        if (!a.failureCode.empty()) ++u.failures;
        if (a.cost.known) u.knownCost += a.cost.amount;
        else ++u.unknownCostAttempts;
    }
    return out;
}

std::string BudgetLedger::summary() const {
    const auto& t = totals_;
    std::string s = "attempts=" + std::to_string(t.attempts) + " requests=" + std::to_string(t.requestsSent) + " input_tokens=" +
                    std::to_string(t.inputTokens) + " output_tokens=" + std::to_string(t.outputTokens) +
                    (t.reasoningTokens > 0 ? " (of which reasoning_tokens=" + std::to_string(t.reasoningTokens) + ")" : std::string()) + " cost=";
    if (t.unknownCostAttempts > 0)
        s += "unknown for " + std::to_string(t.unknownCostAttempts) + " attempt(s) (no or incomplete user price); known part " + fmt(t.knownCost) +
             (t.currency.empty() ? "" : " " + t.currency);
    else
        s += fmt(t.knownCost) + (t.currency.empty() ? "" : " " + t.currency) + " (estimate from user prices)";
    for (const auto& a : attempts_) {
        s += "\n#" + std::to_string(a.sequence) + " retry=" + std::to_string(a.retryIndex) + (a.sent ? " sent" : " not-sent") +
             " in=" + std::to_string(a.chargedInput) + " out=" + std::to_string(a.chargedOutput) + (a.usageReported ? "" : " (usage not reported)") +
             " cost=" + formatCost(a.cost) + (a.approvedOverCap ? " approved-over-cap" : "") + (a.approvedUnpriced ? " approved-unpriced" : "") +
             (a.failureCode.empty() ? "" : " failure=" + a.failureCode) +
             (a.account.empty() ? "" : " account=" + a.account);
    }
    return s;
}

// ---------------- decorator ----------------
bool failedBeforeSending(const ProviderFailure& f) {
    switch (f.kind) {
        case FailureKind::Offline:
        case FailureKind::PolicyRefused:
        case FailureKind::ConsentRequired:
        case FailureKind::CredentialMissing:
        case FailureKind::Unsupported:
        case FailureKind::RemoteFallbackRefused:
        case FailureKind::LimitExceeded:
            return f.httpStatus == 0;
        case FailureKind::InvalidRequest:
            return f.httpStatus == 0;
        case FailureKind::Cancelled:
            return f.httpStatus == 0 && (f.code == "budget.cancelled" || f.message.find("before request") != std::string::npos);
        default:
            return false;
    }
}

BudgetedProvider::BudgetedProvider(ModelProvider& inner, BudgetLimits limits, PriceTable prices, OverCapApprover approver, BudgetClock* clock)
    : inner_(inner), limits_(limits), prices_(std::move(prices)), approver_(std::move(approver)), clock_(clock ? *clock : steadyBudgetClock()) {
    startMs_ = clock_.nowMs();
}

std::string BudgetedProvider::pricingModel(const StructuredRequest& req, const StructuredResponse* r) const {
    std::string planned = !req.model.empty() ? req.model : !defaultModel_.empty() ? defaultModel_ : learnedModel_;
    // After the exchange, the model the provider reports wins when it is priced (or nothing else is known).
    if (r && !r->model.empty() && (prices_.find(r->model) || planned.empty())) return r->model;
    return planned;
}

void BudgetedProvider::cancel() {
    cancelled_ = true;
    inner_.cancel();
}

void BudgetedProvider::resetCancel() {
    cancelled_ = false;
    inner_.resetCancel();
}

std::optional<ProviderFailure> BudgetedProvider::preflight(const StructuredRequest& req, const std::string& model, int retryIndex, bool* approved,
                                                           bool* approvedUnpriced) {
    const auto& t = ledger_.totals();
    const PreflightEstimate est = preflightEstimate(req, prices_, model);
    const std::int64_t in = est.inputTokens;
    const std::int64_t out = est.outputTokens;
    // RP-179 C12-R1: a billable request without a complete price is not admitted silently. Only the person's recorded
    // approval admits it (the over-cap approver is not asked); nothing is sent otherwise and nothing is retried.
    *approvedUnpriced = false;
    if (unpriced_.billable && !est.cost.known) {
        if (!unpriced_.approvedByPerson)
            return makeFailure(FailureKind::LimitExceeded, kPriceMissingCode,
                               "no price is configured for the billable model '" + (model.empty() ? std::string("(none)") : model) + "' (" +
                                   est.cost.reason +
                                   "): the preflight cost estimate cannot be made and the spend would be unknown. Enter the model's input and "
                                   "output prices (Provider studio, Cost and budget), or explicitly approve sending without a price there; "
                                   "nothing was sent");
        *approvedUnpriced = true;
    }
    std::vector<OverCapRequest> crossed;
    auto cross = [&](BudgetDimension d, double limit, double used, double worst, std::string reason) {
        crossed.push_back({d, limit, used, worst, retryIndex, std::move(reason)});
    };
    if (limits_.maxRequests > 0 && t.requestsSent + 1 > limits_.maxRequests)
        cross(BudgetDimension::Requests, limits_.maxRequests, t.requestsSent, 1, "one more request would exceed the request limit");
    if (limits_.maxInputTokens > 0 && t.inputTokens + in > limits_.maxInputTokens)
        cross(BudgetDimension::InputTokens, static_cast<double>(limits_.maxInputTokens), static_cast<double>(t.inputTokens), static_cast<double>(in),
              "the input upper estimate could exceed the input-token limit");
    if (limits_.maxOutputTokens > 0 && t.outputTokens + out > limits_.maxOutputTokens)
        cross(BudgetDimension::OutputTokens, static_cast<double>(limits_.maxOutputTokens), static_cast<double>(t.outputTokens), static_cast<double>(out),
              "the maximum output of this request could exceed the output-token limit");
    if (limits_.maxTotalTokens > 0 && t.inputTokens + t.outputTokens + in + out > limits_.maxTotalTokens)
        cross(BudgetDimension::TotalTokens, static_cast<double>(limits_.maxTotalTokens), static_cast<double>(t.inputTokens + t.outputTokens),
              static_cast<double>(in + out), "this request could exceed the total-token limit");
    if (limits_.maxCost > 0) {
        const auto& c = est.cost;
        if (!c.known)
            cross(BudgetDimension::Cost, limits_.maxCost, t.knownCost, 0, "cost unknown: " + c.reason + "; the cost limit cannot be enforced");
        else if (t.unknownCostAttempts > 0)
            cross(BudgetDimension::Cost, limits_.maxCost, t.knownCost, c.amount, "cost unknown: earlier attempts in this session have no price");
        else if (t.knownCost + c.amount > limits_.maxCost)
            cross(BudgetDimension::Cost, limits_.maxCost, t.knownCost, c.amount, "the worst-case cost of this request could exceed the cost limit");
    }
    if (limits_.maxDurationMs > 0) {
        const auto elapsed = clock_.nowMs() - startMs_;
        if (elapsed >= limits_.maxDurationMs)
            cross(BudgetDimension::Duration, static_cast<double>(limits_.maxDurationMs), static_cast<double>(elapsed), 0, "the session time limit has elapsed");
    }
    for (const auto& o : crossed) {
        if (!approver_ || !approver_(o)) {
            const std::string dim = budgetDimensionName(o.dimension);
            return makeFailure(FailureKind::LimitExceeded, "budget." + dim,
                               dim + " limit " + fmt(o.limit, "%g") + " (used " + fmt(o.used, "%g") + ", this attempt up to " + fmt(o.worstCase, "%g") +
                                   "): " + o.reason + "; not approved, nothing was sent");
        }
    }
    *approved = !crossed.empty();
    return std::nullopt;
}

std::optional<ProviderFailure> BudgetedProvider::pace(std::int64_t* waited) {
    *waited = 0;
    if (limits_.requestsPerMinute <= 0) return std::nullopt;
    const auto now = clock_.nowMs();
    while (!sendTimes_.empty() && sendTimes_.front() <= now - 60000) sendTimes_.pop_front();
    if (static_cast<int>(sendTimes_.size()) < limits_.requestsPerMinute) return std::nullopt;
    const std::int64_t wait = sendTimes_.front() + 60000 - now;
    if (limits_.maxDurationMs > 0 && now - startMs_ + wait > limits_.maxDurationMs)
        return makeFailure(FailureKind::LimitExceeded, "budget.pace",
                           "the requests-per-minute pace needs a wait of " + seconds(wait) + ", longer than the remaining session time; nothing was sent");
    if (!clock_.sleepMs(wait, cancelled_)) return makeFailure(FailureKind::Cancelled, "budget.cancelled", "cancelled while pacing; nothing was sent");
    *waited = wait;
    return std::nullopt;
}

void BudgetedProvider::recordResult(const StructuredRequest& req, const std::string& model, int retryIndex, bool approved, std::int64_t waited,
                                    const StructuredResponse& r, bool approvedUnpriced) {
    AttemptRecord a;
    a.retryIndex = retryIndex;
    a.model = model;
    a.approvedOverCap = approved;
    a.approvedUnpriced = approvedUnpriced;
    a.waitBeforeMs = waited;
    if (accountLabel_) a.account = accountLabel_();
    a.failureCode = r.ok ? std::string() : r.failure.code;
    a.sent = r.ok || !failedBeforeSending(r.failure);
    a.usage = r.usage;
    a.usageReported = r.usage.reported;
    if (!a.sent) {
        a.cost = {true, 0, {}, "not sent"};
    } else if (r.usage.reported) {
        a.chargedInput = r.usage.inputTokens + r.usage.cacheCreationInputTokens + r.usage.cacheReadInputTokens;
        a.chargedOutput = r.usage.outputTokens;
        a.cost = estimateCost(r.usage, prices_, model);
    } else if (!r.ok && r.failure.httpStatus >= 400) {
        a.cost = {true, 0, {}, "error response (HTTP " + std::to_string(r.failure.httpStatus) + "), no usage reported; assumed not billed"};
    } else {
        TokenUsage worst;
        worst.inputTokens = estimateInputTokensUpperBound(req);
        worst.outputTokens = req.maxTokens > 0 ? req.maxTokens : 0;
        a.chargedInput = worst.inputTokens;
        a.chargedOutput = worst.outputTokens;
        a.cost = estimateCost(worst, prices_, model);
        a.cost.reason = "usage not reported; worst case charged; " + a.cost.reason;
    }
    ledger_.record(std::move(a));
}

StructuredResponse BudgetedProvider::send(const StructuredRequest& req) {
    StructuredResponse r = sendOnce(req);
    // MG-832: the cancel this send observed is consumed with it (here and in the layers below); never resent.
    if (cancelled_.exchange(false)) inner_.resetCancel();
    return r;
}

StructuredResponse BudgetedProvider::sendOnce(const StructuredRequest& req) {
    if (auto v = validateLimits(limits_); !v.ok())
        return failedResponse(inner_, makeFailure(FailureKind::InvalidRequest, v.error().code, v.error().message));
    const RetryPolicy policy = policy_ ? *policy_ : rateLimitOnlyPolicy(limits_.maxRateLimitRetries, limits_.maxRetryWaitMs);
    if (auto v = validateRetryPolicy(policy); !v.ok())
        return failedResponse(inner_, makeFailure(FailureKind::InvalidRequest, v.error().code, v.error().message));
    int retry = 0;
    std::int64_t waitBefore = 0;
    std::int64_t retryWaited = 0;  // MG-177: total retry waiting in this call
    for (;;) {
        const std::string model = pricingModel(req, nullptr);
        auto refuse = [&](ProviderFailure f) {
            auto r = failedResponse(inner_, std::move(f));
            recordResult(req, model, retry, false, waitBefore, r);
            return r;
        };
        if (cancelled_) return refuse(makeFailure(FailureKind::Cancelled, "budget.cancelled", "cancelled before request; nothing was sent"));
        bool approved = false;
        bool approvedUnpriced = false;
        if (auto f = preflight(req, model, retry, &approved, &approvedUnpriced)) return refuse(*f);
        std::int64_t paced = 0;
        if (auto f = pace(&paced)) return refuse(*f);
        waitBefore += paced;
        auto r = inner_.send(req);
        recordResult(req, pricingModel(req, &r), retry, approved, waitBefore, r, approvedUnpriced);
        if (r.ok && !r.model.empty()) learnedModel_ = r.model;
        if (ledger_.attempts().back().sent) sendTimes_.push_back(clock_.nowMs());
        if (r.ok) return r;
        // MG-177: one retry loop; the policy decides (default: MG-176 rate-limit-only behaviour).
        const auto decision = decideRetry(policy, r.failure, retry, retryWaited);
        if (!decision.retry) {
            r.failure.message += decision.note;
            return r;
        }
        ++retry;
        retryWaited += decision.waitMs;
        waitBefore = decision.waitMs;
        if (!clock_.sleepMs(decision.waitMs, cancelled_))
            return refuse(makeFailure(FailureKind::Cancelled, "budget.cancelled", "cancelled while waiting to retry a rate limit; nothing more was sent"));
    }
}

}  // namespace mg::ai
