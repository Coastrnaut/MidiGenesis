// MG-176 cost and rate budget: user-priced cost estimates, worst-case preflight with explicit over-cap approval,
// per-attempt ledger, local pace and bounded, visible rate-limit retries. Core module: no Qt, no network.
#include "midigenesis/ai/budget.h"

#include <algorithm>
#include <cstring>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <exception>
#include <optional>
#include <thread>

#include "midigenesis/ai/key_ring.h"  // MG-5240: keyRingCostWithoutUsage
#include "midigenesis/ai/model_names.h"
#include "midigenesis/ai/privacy.h"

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
    if (!validPrice(p.inputPerMTok) || !validPrice(p.outputPerMTok) || !validPrice(p.cacheWritePerMTok) || !validPrice(p.cacheReadPerMTok) || p.maxPromptTokens < 0)
        return Result<bool>::fail("budget.price_invalid", "prices must be finite numbers >= 0 per million tokens");
    prices_[p.model] = std::move(p);
    return true;
}

std::optional<ModelPrice> PriceTable::find(const std::string& model) const {
    auto it = prices_.find(model);
    if (it == prices_.end()) return std::nullopt;
    return it->second;
}

namespace {
// `served` is `asked` followed by "-" and eight digits: the same model under its dated name.
bool datedName(const std::string& served, const std::string& asked) {
    return !asked.empty() && served.size() == asked.size() + 9 && served.compare(0, asked.size(), asked) == 0 && served[asked.size()] == '-' &&
           std::all_of(served.end() - 8, served.end(), [](char c) { return c >= '0' && c <= '9'; });
}
// MG-4842 (ruling 610): the limit is the one of the model's own price row; no model id is written here (MG-5239).
bool aboveStoredLimit(const TokenUsage& u, const PriceTable& prices, const std::string& model) {
    const auto p = prices.find(model);
    return p && p->maxPromptTokens > 0 && u.inputTokens + u.cacheCreationInputTokens + u.cacheReadInputTokens > p->maxPromptTokens;
}

CostEstimate costAtStoredPrice(const TokenUsage& u, const PriceTable& prices, const std::string& model) {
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
}  // namespace

CostEstimate estimateCost(const TokenUsage& u, const PriceTable& prices, const std::string& model) {
    const auto price = aboveStoredLimit(u, prices, model) ? prices.find(model) : std::nullopt;
    if (price) return {false, 0, price->currency, kLongPromptReason};
    return costAtStoredPrice(u, prices, model);
}

CostEstimate bookedCostOf(const TokenUsage& u, const PriceTable& prices, const std::string& model) {
    CostEstimate c = costAtStoredPrice(u, prices, model);
    if (c.known && aboveStoredLimit(u, prices, model)) {
        c.amount *= 5;
        c.reason = kLongPromptReason;
    }
    return c;
}

std::string billedModel(const PriceTable& prices, const std::string& asked, const std::string& served) {
    if (served.empty()) return asked;
    return datedName(served, asked) && !prices.find(served) ? asked : served;
}

std::string formatCost(const CostEstimate& c) {
    if (!c.known) return "unknown (" + c.reason + ")";
    return fmt(c.amount) + " " + (c.currency.empty() ? std::string("(no currency)") : c.currency) + " (" + c.reason + ")";
}

std::int64_t estimateInputTokensUpperBound(const StructuredRequest& req) {
    std::size_t chars = req.system.size();
    std::int64_t thinking = 0;
    for (const auto& t : req.turns) {
        std::size_t own = t.text.size() + t.role.size();
        // Tool-loop turns: the assistant's tool calls and the tool results are sent as input too.
        for (const auto& c : t.toolCalls) own += c.id.size() + c.name.size() + c.input.dump().size();
        for (const auto& r : t.toolResults) own += r.toolUseId.size() + r.content.size();
        chars += own;
        if (t.contentBlocks.empty()) continue;
        // MG-5240: an answer that goes back with its thinking. The service bills all of it as input, also the thinking that it only
        // sent as a short signature, so the answer counts at least what the service counted for it, or its size when that is more.
        std::size_t kept = own;
        for (const auto& b : t.contentBlocks)
            if (const std::string type = b["type"].asString(); type != "text" && type != "tool_use") kept += b.dump().size();
        const auto bytes = static_cast<std::int64_t>((kept + 1) / 2);
        thinking += std::max<std::int64_t>(0, std::max(std::min<std::int64_t>(t.answerTokens, 1'000'000'000), bytes) - static_cast<std::int64_t>(own / 2));
    }
    for (const auto& t : req.tools) chars += t.name.size() + t.description.size() + t.inputSchema.dump().size();
    if (req.outputSchema) chars += req.outputSchema->dump().size();
    const auto turns = static_cast<std::int64_t>(req.turns.size()) + 1;  // +1 for the system/tool preamble
    return static_cast<std::int64_t>((chars + 1) / 2) + 16 * turns + thinking;
}

PreflightEstimate preflightEstimate(const StructuredRequest& req, const PriceTable& prices, const std::string& model) {
    PreflightEstimate e;
    e.inputTokens = estimateInputTokensUpperBound(req);
    e.outputTokens = req.maxTokens > 0 ? req.maxTokens : 0;
    TokenUsage worst;
    worst.inputTokens = e.inputTokens;
    worst.outputTokens = e.outputTokens;
    e.cost = estimateCost(worst, prices, model);
    if (req.cachePrefix && e.cost.known) {
        // MG-1330: how much is written to or read from the cache is only known afterwards, so the whole input counts at
        // the dearer of the input and the cache-write price. Without both cache prices the cost is unknown, never lower.
        TokenUsage read, write;
        read.cacheReadInputTokens = 1;
        write.cacheCreationInputTokens = e.inputTokens;
        write.outputTokens = e.outputTokens;
        const CostEstimate readCost = estimateCost(read, prices, model), writeCost = estimateCost(write, prices, model);
        if (!readCost.known) e.cost = readCost;
        else if (!writeCost.known || writeCost.amount > e.cost.amount) e.cost = writeCost;
    }
    if (e.cost.known) e.cost.reason = "preflight estimate from user prices and token estimates";
    return e;
}

PreflightEstimate worstCaseWith(PreflightEstimate worst, const TokenUsage& counts, const PriceTable& prices, const std::string& model) {
    const auto good = [](std::int64_t n) { return std::clamp<std::int64_t>(n, 0, 1'000'000'000'000); };  // no overflow from an absurd count
    const auto costOf = [&](std::int64_t input, std::int64_t output, bool cacheWrite) {
        TokenUsage u;
        (cacheWrite ? u.cacheCreationInputTokens : u.inputTokens) = input;
        u.outputTokens = output;
        return bookedCostOf(u, prices, model);
    };
    const std::int64_t input = good(good(counts.inputTokens) + good(counts.cacheCreationInputTokens) + good(counts.cacheReadInputTokens));
    const std::int64_t output = good(counts.outputTokens);
    if (input <= worst.inputTokens && output <= worst.outputTokens) return worst;
    // A prompt that may have been written to the cache was held at the dearer price (MG-1330); it stays there.
    const CostEstimate plain = costOf(worst.inputTokens, worst.outputTokens, false);
    const bool cacheWrite = counts.cacheCreationInputTokens > 0 || (plain.known && worst.cost.known && worst.cost.amount > plain.amount + 1e-9);
    worst.inputTokens = std::max(worst.inputTokens, input);
    worst.outputTokens = std::max(worst.outputTokens, output);
    for (const bool dearer : {false, true}) {
        if (dearer && !cacheWrite) continue;
        const CostEstimate c = costOf(worst.inputTokens, worst.outputTokens, dearer);
        if (worst.cost.known && c.known) worst.cost.amount = std::max(worst.cost.amount, c.amount);
    }
    return worst;
}

namespace {
// The held tokens at the prices of `model`; `stored`: the input at the price for storing it.
CostEstimate heldAt(const PreflightEstimate& held, const PriceTable& prices, const std::string& model, bool stored) {
    TokenUsage u;
    (stored ? u.cacheCreationInputTokens : u.inputTokens) = held.inputTokens;
    u.outputTokens = held.outputTokens;
    return estimateCost(u, prices, model);
}
// Whether the input was held at the price for storing it.
bool heldAsStored(const PreflightEstimate& held, const PriceTable& prices, const std::string& asked) {
    const CostEstimate plain = heldAt(held, prices, asked, false);
    return held.cost.known && (!plain.known || held.cost.amount > plain.amount + 1e-9);
}
}  // namespace

AnswerWorstCase worstCaseOfAnswer(const PreflightEstimate& held, const TokenUsage& counts, const PriceTable& prices, const std::string& asked,
                                  const std::string& served) {
    AnswerWorstCase w{worstCaseWith(held, counts, prices, asked), asked};
    const std::string billed = billedModel(prices, asked, served);
    if (billed == asked) return w;
    PreflightEstimate other = held;
    other.cost = heldAt(held, prices, billed, heldAsStored(held, prices, asked));
    if (!held.cost.known) {  // nothing shows whether the input was to be stored: the dearer price
        const CostEstimate stored = heldAt(held, prices, billed, true);
        if (stored.known && other.cost.known && stored.amount > other.cost.amount) other.cost = stored;
    }
    if (!other.cost.known) {
        w.priceUnknown = held.cost.known;
        return w;
    }
    other = worstCaseWith(other, counts, prices, billed);
    if (w.estimate.cost.known && other.cost.amount <= w.estimate.cost.amount) return w;
    return {other, billed, true, false};
}

std::string worstCaseReason(const AnswerWorstCase& worst, const std::string& served, const std::string& before) {
    return "usage not reported; worst case counted; " + (worst.priceUnknown ? "cost unknown: no price for " + clipModelName(served) + ", which answered; " : std::string()) + before +
           (worst.higher ? "; another model answered, the higher price is booked" : "");
}

AnswerBooking bookAnswer(const PreflightEstimate& reserved, const TokenUsage& usage, const PriceTable& prices, const std::string& asked,
                         const std::string& served, bool nameMissing) {
    AnswerBooking b;
    const std::string model = billedModel(prices, asked, served);
    const auto price = nameMissing ? std::nullopt : prices.find(model);
    const CostEstimate known = price && usage.reported ? estimateCost(usage, prices, model) : CostEstimate{};
    b.priceUnknown = !price || (usage.reported && !known.known);
    if (price && model != asked) {
        const auto first = prices.find(asked);
        const auto higher = [](const std::optional<double>& x, const std::optional<double>& y) { return x && (!y || *x > *y); };
        b.dearer = !first || higher(price->inputPerMTok, first->inputPerMTok) || higher(price->outputPerMTok, first->outputPerMTok) ||
                   higher(price->cacheWritePerMTok, first->cacheWritePerMTok) || higher(price->cacheReadPerMTok, first->cacheReadPerMTok);
    }
    if (known.known) {
        b.cost = known;
        return b;
    }
    // The reservation, or more: at the prices that the answer can have had.
    std::vector<std::string> models{asked};
    if (b.priceUnknown) {
        for (const auto& [name, p] : prices.all()) models.push_back(name);
    } else {
        models.push_back(model);
    }
    const bool stored = heldAsStored(reserved, prices, asked);
    b.cost = reserved.cost;
    for (const std::string& m : models) {
        CostEstimate c;
        if (usage.reported) {
            c = bookedCostOf(usage, prices, m);
        } else {
            PreflightEstimate at = reserved;
            if (m != asked) at.cost = heldAt(reserved, prices, m, stored);
            c = worstCaseWith(at, usage, prices, m).cost;
        }
        if (c.known && (!b.cost.known || c.amount > b.cost.amount)) b.cost = c;
    }
    return b;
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
    r.paceFromHeaders = a.paceFromHeaders || b.paceFromHeaders;  // MG-1369
    r.unconfirmed = a.unconfirmed.empty() ? b.unconfirmed : a.unconfirmed;  // MG-4379: a lost limit stays lost
    r.songReadOnly = a.songReadOnly.empty() ? b.songReadOnly : a.songReadOnly;  // MG-4650: a read-only song stays refused
    return r;
}

std::string limitsUnconfirmedText(const std::string& unconfirmed) {
    if (unconfirmed == kParametersUnreadable) return unconfirmed + " cannot be read; connect the model again there; nothing was sent";
    return unconfirmed + " cannot be read from the settings; check the limits in the Provider studio (Cost and budget) and press "
                         "\"Use these limits\"; nothing was sent";  // short: the Composer session's log keeps 300 bytes a line
}

std::string limitReachedText(const BudgetLimits& limits, const OverCapRequest& over, const std::string& including, const std::string& currency) {
    const bool cost = over.dimension == BudgetDimension::Cost;
    const std::string& place = cost ? limits.costPlace : over.dimension == BudgetDimension::Requests ? limits.requestsPlace
                             : over.dimension == BudgetDimension::TotalTokens ? limits.totalTokensPlace : std::string();
    if (place.empty()) return {};
    const auto amount = [cost](double v) {
        if (cost) return fmt(v, "%.6g");
        std::string s = fmt(v, "%.0f");
        for (int i = static_cast<int>(s.size()) - 3; i > 0; i -= 3) s.insert(static_cast<std::size_t>(i), ",");
        return s;
    };
    const std::string name = cost ? "cost" : over.dimension == BudgetDimension::Requests ? "request" : "token";
    const std::string limit = "your " + name + " limit of " + amount(over.limit) + (cost && !currency.empty() ? " " + currency : std::string());
    if (over.reason == kThisCostUnknown) return limit + " cannot be checked: this model has no price; nothing was sent. The limit is set in " + place;
    if (over.reason == kOpenBatchCostUnknown)  // opening the studio again would not help: the open batch is counted there too
        return limit + " cannot be checked: an open batch has no known price; nothing was sent. Get its results in the Provider studio, or remove the limit in " + place;
    if (over.reason == kEarlierCostUnknown)
        return limit + " cannot be checked: an earlier request has no known price; nothing was sent. Remove the limit in " + place;  // MG-4650 (FR-012)
    return "it could go past " + limit + " (used " + amount(over.used) + " since this window opened or since its newest new count, this request up to " + amount(over.worstCase) +
           (including.empty() ? including : ", with " + including) + "); nothing was sent. The limit is set in " + place;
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
    if (a.lateCancel) ++totals_.lateCancelledAttempts;  // MG-2648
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
             (a.armWaitMs >= 0 ? " arm_wait=" + (a.armWaitGiven ? std::to_string(a.armWaitMs) : std::string("0(no retry-after)")) : std::string()) +  // MG-1363: only when set
             (a.account.empty() ? "" : " account=" + a.account);
        if (!a.paceSource.empty()) s += " pace=" + (a.paceWaitMs > 0 ? std::to_string(a.paceWaitMs) + "(" + a.paceSource + ")" : a.paceSource);  // MG-1369
    }
    return s;
}

// ---------------- MG-678: cap hits ----------------
void BudgetLedger::markArmWait(std::int64_t ms, bool given) {
    if (attempts_.empty()) return;
    attempts_.back().armWaitMs = ms;
    attempts_.back().armWaitGiven = given;
}

void BudgetLedger::recordCapHit(const std::string& callClass, BudgetDimension d, bool approved) {
    auto& c = capHits_[callClass.empty() ? std::string(kUnlabelledCallClass) : callClass][budgetDimensionName(d)];
    ++c.hits;
    if (approved) ++c.approved;
    else ++c.refused;
}

Json BudgetLedger::capHitsJson() const {
    Json out = Json::object();
    for (const auto& [cls, dims] : capHits_) {
        Json d = Json::object();
        for (const auto& [dim, c] : dims) {
            Json e = Json::object();
            e["hits"] = c.hits;
            e["refused"] = c.refused;
            e["approved"] = c.approved;
            d[dim] = std::move(e);
        }
        out[cls] = std::move(d);
    }
    return out;
}

// ---------------- MG-2648: stop reasons per call class ----------------
void BudgetLedger::recordStop(const std::string& callClass, StopReason r) {
    auto& c = stops_[callClass.empty() ? std::string(kUnlabelledCallClass) : callClass];
    ++c.sent;
    if (r == StopReason::MaxTokens) ++c.maxTokens;
    else if (r == StopReason::None) ++c.stopUnknown;
}

Json BudgetLedger::countersJson() const {
    Json out = Json::object();
    out["cap_hits"] = capHitsJson();
    Json scope = Json::object();
    scope["counts"] = Json("events");
    Json ne = Json::array();
    ne.push(Json("musical_quality"));
    scope["not_established"] = std::move(ne);
    out["scope"] = std::move(scope);
    Json stops = Json::object();
    for (const auto& [cls, c] : stops_) {
        Json e = Json::object();
        e["sent"] = c.sent;
        e["max_tokens"] = c.maxTokens;
        e["stop_unknown"] = c.stopUnknown;
        stops[cls] = std::move(e);
    }
    out["stops"] = std::move(stops);
    return out;
}

// ---------------- MG-678: plan precheck ----------------
bool PlanPrecheck::admitted() const {
    return std::none_of(lines.begin(), lines.end(), [](const PlanShareLine& l) { return l.over; }) && !(steps && steps->over) &&
           !(wait && wait->over);
}

std::vector<std::string> PlanPrecheck::failedChecks() const {
    std::vector<std::string> out;
    if (std::any_of(lines.begin(), lines.end(), [](const PlanShareLine& l) { return l.over; })) out.emplace_back(kPlanOverShareCode);
    if (steps && steps->over) out.emplace_back(kPlanOverStepsCode);
    if (wait && wait->over) out.emplace_back(kPlanWaitOverBoundCode);
    return out;
}

std::string PlanPrecheck::message() const {
    std::string parts;
    for (const auto& l : lines) {
        if (!l.over) continue;
        if (!parts.empty()) parts += ", ";
        const char* f = l.dimension == BudgetDimension::Cost ? "%.6f" : "%g";
        parts += budgetDimensionName(l.dimension) + " (share " + fmt(l.share, f) + ", plan " + fmt(l.plan, f) + ")";
    }
    std::string text;
    if (!parts.empty()) text = "plan over the role's share: " + parts;
    // MG-2648: the step allowance and the wait bound, each named on its own.
    if (steps && steps->over)
        text += (text.empty() ? "" : "; ") + std::string("plan over the step allowance (allowance ") + std::to_string(steps->allowance) +
                ", plan " + std::to_string(steps->calls) + ")";
    if (wait && wait->over)
        text += (text.empty() ? "" : "; ") + std::string("plan waits longer than allowed (bound ") + std::to_string(wait->boundMs) +
                " ms, pace wait " + std::to_string(wait->paceWaitMs) + " ms)";
    if (text.empty()) return {};
    return text + "; nothing was sent";
}

Json PlanPrecheck::toJson() const {
    Json o = Json::object();
    o["admitted"] = admitted();
    o["calls"] = calls;
    o["roles"] = roles;
    Json ls = Json::array();
    for (const auto& l : lines) {
        Json e = Json::object();
        e["dimension"] = budgetDimensionName(l.dimension);
        e["limit"] = l.limit;
        e["used"] = l.used;
        e["remaining"] = l.remaining;
        e["share"] = l.share;
        e["plan"] = l.plan;
        e["over"] = l.over;
        ls.push(std::move(e));
    }
    o["lines"] = std::move(ls);
    if (bounded) {  // MG-2648; absent without bounds, so the MG-678 JSON is unchanged
        o["late_cancelled"] = lateCancelled;
        if (steps) {
            Json e = Json::object();
            e["allowance"] = steps->allowance;
            e["calls"] = steps->calls;
            e["with_retries"] = steps->withRetries;
            e["over"] = steps->over;
            o["steps"] = std::move(e);
        }
        if (wait) {
            Json e = Json::object();
            e["bound_ms"] = wait->boundMs;
            e["pace_wait_ms"] = wait->paceWaitMs;
            e["retry_wait_worst_ms"] = wait->retryWaitWorstMs;
            e["over"] = wait->over;
            e["may_exceed"] = wait->mayExceed;
            o["wait"] = std::move(e);
        }
    }
    return o;
}

Result<PlanPrecheck> precheckPlanBudget(const std::vector<StructuredRequest>& plan, int rolesSharing, const BudgetLimits& limits,
                                        const BudgetTotals& used, const PriceTable& prices, const std::string& model) {
    if (rolesSharing < 1)
        return Result<PlanPrecheck>::fail(kPlanInvalidCode, "the number of roles sharing the budget must be at least 1 (got " +
                                                                std::to_string(rolesSharing) + "); nothing was sent");
    PlanPrecheck p;
    p.roles = rolesSharing;
    p.calls = static_cast<int>(plan.size());
    double in = 0, out = 0, cost = 0;
    bool costKnown = true;
    for (const auto& r : plan) {
        const auto est = preflightEstimate(r, prices, r.model.empty() ? model : r.model);
        in += static_cast<double>(est.inputTokens);
        out += static_cast<double>(est.outputTokens);
        if (est.cost.known) cost += est.cost.amount;
        else costKnown = false;
    }
    auto line = [&](BudgetDimension d, double limit, double usedValue, double planValue, bool countDimension) {
        PlanShareLine l;
        l.dimension = d;
        l.limit = limit;
        l.used = usedValue;
        l.remaining = std::max(0.0, limit - usedValue);
        l.share = countDimension ? std::ceil(l.remaining / rolesSharing) : l.remaining / rolesSharing;
        l.plan = planValue;
        l.over = planValue > l.share;
        p.lines.push_back(l);
        return &p.lines.back();
    };
    const double usedIn = static_cast<double>(used.inputTokens), usedOut = static_cast<double>(used.outputTokens);
    if (limits.maxRequests > 0) line(BudgetDimension::Requests, limits.maxRequests, used.requestsSent, static_cast<double>(plan.size()), true);
    if (limits.maxInputTokens > 0) line(BudgetDimension::InputTokens, static_cast<double>(limits.maxInputTokens), usedIn, in, true);
    if (limits.maxOutputTokens > 0) line(BudgetDimension::OutputTokens, static_cast<double>(limits.maxOutputTokens), usedOut, out, true);
    if (limits.maxTotalTokens > 0) line(BudgetDimension::TotalTokens, static_cast<double>(limits.maxTotalTokens), usedIn + usedOut, in + out, true);
    if (limits.maxCost > 0) {
        auto* l = line(BudgetDimension::Cost, limits.maxCost, used.knownCost, cost, false);
        // An unknown cost (no complete price, or earlier unpriced attempts) cannot be shown to fit the share.
        if (!plan.empty() && (!costKnown || used.unknownCostAttempts > 0)) l->over = true;
    }
    p.lateCancelled = used.lateCancelledAttempts;
    return p;
}

Result<PlanPrecheck> precheckPlanBudget(const std::vector<StructuredRequest>& plan, int rolesSharing, const BudgetLimits& limits,
                                        const BudgetTotals& used, const PriceTable& prices, const std::string& model, const PlanBounds& bounds) {
    if (bounds.stepAllowance && *bounds.stepAllowance < 0)
        return Result<PlanPrecheck>::fail(kPlanInvalidCode, "the step allowance must be 0 (no check) or more (got " +
                                                                std::to_string(*bounds.stepAllowance) + "); nothing was sent");
    if (bounds.maxWaitMs && (*bounds.maxWaitMs < 0 || *bounds.maxWaitMs > kMaxPlanWaitBoundMs))
        return Result<PlanPrecheck>::fail(kPlanInvalidCode, "the wait bound must be 0 (no check) or 1.." + std::to_string(kMaxPlanWaitBoundMs) +
                                                                " ms (got " + std::to_string(*bounds.maxWaitMs) + "); nothing was sent");
    auto r = precheckPlanBudget(plan, rolesSharing, limits, used, prices, model);
    if (!r.ok()) return r;
    PlanPrecheck p = r.value();
    p.bounded = bounds.stepAllowance.has_value() || bounds.maxWaitMs.has_value();
    const int calls = p.calls;
    if (bounds.stepAllowance && *bounds.stepAllowance > 0) {
        PlanStepLine s;
        s.allowance = *bounds.stepAllowance;
        s.calls = calls;
        s.withRetries = calls * (1 + std::max(0, limits.maxRateLimitRetries));
        s.over = calls > s.allowance;
        p.steps = s;
    }
    if (bounds.maxWaitMs && *bounds.maxWaitMs > 0) {
        PlanWaitLine w;
        w.boundMs = *bounds.maxWaitMs;
        if (limits.requestsPerMinute > 0 && calls > 1) {
            const std::int64_t gap = (60000 + limits.requestsPerMinute - 1) / limits.requestsPerMinute;  // ceil(60000 / rpm)
            w.paceWaitMs = static_cast<std::int64_t>(calls - 1) * gap;
        }
        w.retryWaitWorstMs = static_cast<std::int64_t>(calls) * std::max(0, limits.maxRateLimitRetries) * std::max(0, limits.maxRetryWaitMs);
        w.over = w.paceWaitMs > w.boundMs;
        w.mayExceed = w.paceWaitMs + w.retryWaitWorstMs > w.boundMs;
        p.wait = w;
    }
    return p;
}

Status planPrecheckGate(const PlanPrecheck& p) {
    if (p.admitted()) return okStatus();
    return Status::fail(p.failedChecks().front(), p.message());
}

// ---------------- decorator ----------------
bool failedBeforeSending(const ProviderFailure& f) {
    if (f.requestLeft) return false;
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
        case FailureKind::SpendLimit:  // MG-1337: the key ring's own refusals come before its one send; a provider's has a status
            return f.httpStatus == 0 && f.code.rfind("keyring.", 0) == 0;
        default:
            return false;
    }
}

bool cliEndedAfterStart(const std::string& code) {
    if (code.rfind("cli.", 0) != 0) return false;
    // Refusals of this program: nothing was started, or it was ended before it got the request (cli.job_object).
    static const std::set<std::string> before = {
        "cli.answer_folder_unwritable", "cli.api_key_env",       "cli.bare_refused",       "cli.binary_unreadable",    "cli.busy",
        "cli.cwd_in_repo",              "cli.effort_invalid",    "cli.flag_forbidden",     "cli.flags_missing",        "cli.job_object",
        "cli.max_turns_invalid",        "cli.model_invalid",     "cli.model_missing",      "cli.not_connected",        "cli.preview_mismatch",
        "cli.prompt_too_long",          "cli.request_too_large", "cli.start_failed",       "cli.stopped",              "cli.tool_name_invalid", "cli.unsupported_request",
        "cli.usage_stop",               "cli.usage_unknown",     "cli.version_changed",    "cli.version_unreadable",
    };
    if (before.count(code)) return false;
    for (const char* group : {"cli.calls.", "cli.proof.", "cli.settings.", "cli.usage."})  // "cli.usage_limit" is no part of the last one
        if (code.rfind(group, 0) == 0) return false;
    return true;
}

bool noAnswerFromModel(const ProviderFailure& f) {
    switch (f.kind) {
        case FailureKind::None:
        case FailureKind::Cancelled:
        case FailureKind::MalformedResponse:
        case FailureKind::Refusal:
        case FailureKind::ContextExhausted: return false;
        default:  // a cut-off answer is an answer
            return f.code != kPrivacyTextTooLong && f.code != "response.truncated" && f.code.rfind("tool.", 0) != 0;
    }
}

bool refusedByProvider(const ProviderFailure& f) {
    if (f.held || f.httpStatus < 400 || f.httpStatus >= 500) return false;
    switch (f.kind) {
        case FailureKind::InvalidRequest:
        case FailureKind::Authentication:
        case FailureKind::Permission:
        case FailureKind::NotFound:
        case FailureKind::RateLimited:
        case FailureKind::SpendLimit: return true;
        default: return false;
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

Result<PlanPrecheck> BudgetedProvider::precheckPlan(const std::vector<StructuredRequest>& plan, int rolesSharing) const {
    return precheckPlanBudget(plan, rolesSharing, limits_, count_ ? count_->totals() : ledger_.totals(), prices_,
                              !defaultModel_.empty() ? defaultModel_ : learnedModel_);
}

Result<PlanPrecheck> BudgetedProvider::precheckPlan(const std::vector<StructuredRequest>& plan, int rolesSharing, const PlanBounds& bounds) const {
    return precheckPlanBudget(plan, rolesSharing, limits_, count_ ? count_->totals() : ledger_.totals(), prices_,
                              !defaultModel_.empty() ? defaultModel_ : learnedModel_, bounds);
}

void BudgetedProvider::cancel() {
    cancelled_ = true;
    inner_.cancel();
}

void BudgetedProvider::resetCancel() {
    cancelled_ = false;
    inner_.resetCancel();
}

std::int64_t BudgetedProvider::waitBeforeSendMs() const {
    const std::int64_t until = waitingUntilMs_;
    return until < 0 ? 0 : std::max<std::int64_t>(1, until - clock_.nowMs());
}

std::int64_t BudgetedProvider::pauseBeforeNextMs() const {  // the limits, the policy and the start time are set before the first send
    // With no request left send() refuses at once, so nothing is waited for. Whoever waits asks here again until the pause is over.
    if (count_ && !approver_ && limits_.maxRequests > 0 && count_->totals().requestsSent >= limits_.maxRequests) return 0;
    const std::int64_t until = holdUntilMs_, now = clock_.nowMs();
    const std::int64_t hold = until - now;
    if (until < 0 || hold <= 0) return 0;
    const bool refused = hold > (policy_ ? policy_->maxRetryWaitMs : limits_.maxRetryWaitMs) ||
                         (limits_.maxDurationMs > 0 && now - startMs_ + hold > limits_.maxDurationMs);  // as pace() decides
    return refused ? 0 : hold;
}

namespace {
ProviderFailure priceMissing(const std::string& model) {
    return makeFailure(FailureKind::LimitExceeded, kPriceMissingCode,
                       "no price for the billable model '" + (model.empty() ? std::string("(none)") : model.substr(0, 60)) +
                           "'; nothing was sent. Enter its price in the Provider studio (Cost and budget), or allow "
                           "sending without a price there");  // short: the session's log keeps 300 bytes a line
}
}  // namespace

std::string songReadOnlyText() {
    return "this song is open read-only in this window, so what a paid request uses could not be counted for it; nothing was sent. "
           "If another window or program has the song open, send from that window, or close the window or program. Then close this "
           "window too, start the studio again and open the song";
}

std::string withoutCountFilePath(const std::string& text) {
    static const std::string kFile = "song-limit-count.txt";
    std::string out = text;
    for (std::size_t end = out.find(kFile); end != std::string::npos; end = out.find(kFile, end)) {
        // The path starts after "count in " or "written to " (the qt layer's two sentences); without one, the text is kept.
        std::size_t start = std::string::npos;
        for (const char* lead : {"count in ", "written to "}) {
            const std::size_t at = out.rfind(lead, end);
            if (at != std::string::npos && (start == std::string::npos || at + std::strlen(lead) > start)) start = at + std::strlen(lead);
        }
        if (start == std::string::npos || start > end) {
            end += kFile.size();
            continue;
        }
        const std::string plain = kFile + " beside the studio settings";
        out.replace(start, end + kFile.size() - start, plain);
        end = start + plain.size();
    }
    return out;
}

std::optional<ProviderFailure> BudgetedProvider::readOnlyRefusal() const {
    if (!limits_.songReadOnly.empty()) return makeFailure(FailureKind::LimitExceeded, kSongReadOnlyCode, limits_.songReadOnly);
    if (readOnlyNow_ && readOnlyNow_()) return makeFailure(FailureKind::LimitExceeded, kSongReadOnlyCode, songReadOnlyText());  // finding 12
    return std::nullopt;
}

std::optional<ProviderFailure> BudgetedProvider::priceRefusal(const std::string& model) const {
    StructuredRequest req;
    req.model = model;
    const std::string priced = pricingModel(req, nullptr);
    if (!unpriced_.billable || unpriced_.approvedByPerson || preflightEstimate(req, prices_, priced).cost.known) return std::nullopt;
    return priceMissing(priced);
}

std::optional<ProviderFailure> BudgetedProvider::preflight(const StructuredRequest& req, const std::string& model, int retryIndex, bool* approved,
                                                           bool* approvedUnpriced) {
    // MG-4354: with a shared count the look and the reservation are one step, so that two providers never pass on the same rest.
    std::unique_lock<std::mutex> lock;
    if (count_) lock = std::unique_lock(count_->m_);
    const BudgetTotals t = count_ ? count_->totalsLocked() : ledger_.totals();
    const std::string including = count_ ? count_->includingLocked() : std::string();  // MG-4735
    const bool openUnpriced = count_ && count_->batchesOpen_.unknownCostAttempts > 0;
    const PreflightEstimate est = preflightEstimate(req, prices_, model);
    const std::int64_t in = est.inputTokens;
    const std::int64_t out = est.outputTokens;
    // RP-179 C12-R1: a billable request without a complete price is not admitted silently. Only the person's recorded
    // approval admits it (the over-cap approver is not asked); nothing is sent otherwise and nothing is retried.
    *approvedUnpriced = false;
    if (!limits_.unconfirmed.empty())  // MG-4379: before every other question
        return makeFailure(FailureKind::LimitExceeded, kLimitsUnconfirmedCode, limitsUnconfirmedText(limits_.unconfirmed));
    if (auto no = readOnlyRefusal())  // MG-4650 (ruling 483, finding 12): nothing is held for a song this window cannot count
        return no;
    if (unpriced_.billable && !est.cost.known) {
        if (!unpriced_.approvedByPerson && est.cost.reason == kLongPromptReason)  // MG-4842: a price is there, but not for this request
            return makeFailure(FailureKind::LimitExceeded, kPriceMissingCode,
                               std::string("the cost of this request is unknown (") + kLongPromptReason +
                                   "); nothing was sent. Make the request shorter, or allow sending without a price in the Provider studio (Cost and budget)");
        if (!unpriced_.approvedByPerson) return priceMissing(model);
        *approvedUnpriced = true;
    }
    // MG-2353: a cap that includes the output cannot bound a request without a positive output limit.
    if ((limits_.maxCost > 0 || limits_.maxOutputTokens > 0 || limits_.maxTotalTokens > 0) && req.maxTokens <= 0)
        return makeFailure(FailureKind::InvalidRequest, kMaxTokensMissingCode,
                           "this request states no positive output limit (max_tokens), so its worst case cannot be bounded by the cost "
                           "or token cap; nothing was sent");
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
            cross(BudgetDimension::Cost, limits_.maxCost, t.knownCost, 0,
                  limits_.costPlace.empty() ? "cost unknown: " + c.reason + "; the cost limit cannot be enforced" : std::string(kThisCostUnknown));
        else if (t.unknownCostAttempts > 0)
            cross(BudgetDimension::Cost, limits_.maxCost, t.knownCost, c.amount, openUnpriced ? kOpenBatchCostUnknown : kEarlierCostUnknown);
        else if (t.knownCost + c.amount > limits_.maxCost)
            cross(BudgetDimension::Cost, limits_.maxCost, t.knownCost, c.amount, "the worst-case cost of this request could exceed the cost limit");
    }
    if (limits_.maxDurationMs > 0) {
        const auto elapsed = clock_.nowMs() - startMs_;
        if (elapsed >= limits_.maxDurationMs)
            cross(BudgetDimension::Duration, static_cast<double>(limits_.maxDurationMs), static_cast<double>(elapsed), 0, "the session time limit has elapsed");
    }
    // MG-678: one cap hit per crossed dimension for the request's call class. Once one dimension is refused the
    // attempt is refused; the remaining crossed dimensions count as refused too (the approver is not asked again).
    const std::string callClass = req.role.empty() ? std::string(kUnlabelledCallClass) : req.role;
    if (lock.owns_lock() && !crossed.empty()) lock.unlock();  // the approver may ask a person
    for (std::size_t i = 0; i < crossed.size(); ++i) {
        const auto& o = crossed[i];
        if (!approver_ || !approver_(o)) {
            for (std::size_t j = i; j < crossed.size(); ++j) ledger_.recordCapHit(callClass, crossed[j].dimension, false);
            const std::string dim = budgetDimensionName(o.dimension);
            if (const std::string said = limitReachedText(limits_, o, including, est.cost.currency); !said.empty())
                return makeFailure(FailureKind::LimitExceeded, "budget." + dim, said);
            return makeFailure(FailureKind::LimitExceeded, "budget." + dim,
                               dim + " limit " + fmt(o.limit, "%g") + " (used " + fmt(o.used, "%g") + ", this attempt up to " + fmt(o.worstCase, "%g") +
                                   "): " + o.reason + "; not approved, nothing was sent");
        }
        ledger_.recordCapHit(callClass, o.dimension, true);
    }
    *approved = !crossed.empty();
    if (count_) {
        if (!lock.owns_lock()) lock.lock();
        BudgetTotals r;
        r.requestsSent = 1;
        r.inputTokens = in;
        r.outputTokens = out;
        if (est.cost.known) r.knownCost = est.cost.amount;
        else r.unknownCostAttempts = 1;
        auto& all = count_->reserved_;
        all.requestsSent += r.requestsSent;
        all.inputTokens += r.inputTokens;
        all.outputTokens += r.outputTokens;
        all.knownCost += r.knownCost;
        all.unknownCostAttempts += r.unknownCostAttempts;
        reservation_ = r;
    }
    return std::nullopt;
}

void SpendCount::startNewCount() {
    std::lock_guard lock(m_);
    booked_ = BudgetLedger{};
    addTotals(batchesUsedBefore_, batchesUsed_);  // ruling 485: the finished test batches start again at 0 too
    batchesUsed_ = BudgetTotals{};
}

BudgetTotals SpendCount::totals() const {
    std::lock_guard lock(m_);
    return totalsLocked();
}

BudgetTotals SpendCount::totalsLocked() const {
    BudgetTotals t = booked_.totals();
    addTotals(t, reserved_);
    addTotals(t, batchesUsed_);
    addTotals(t, batchesOpen_);
    return t;
}

BudgetTotals SpendCount::totalsWithoutBatches() const {
    std::lock_guard lock(m_);
    BudgetTotals t = booked_.totals();
    addTotals(t, reserved_);
    return t;
}

void SpendCount::setBatches(const BudgetTotals& used, const BudgetTotals& open) {
    std::lock_guard lock(m_);
    // The batch books count from the window's start; only what they used after the newest Start a new count counts here.
    const BudgetTotals& b = batchesUsedBefore_;
    batchesUsed_ = BudgetTotals{};
    batchesUsed_.requestsSent = std::max(0, used.requestsSent - b.requestsSent);
    batchesUsed_.inputTokens = std::max<std::int64_t>(0, used.inputTokens - b.inputTokens);
    batchesUsed_.outputTokens = std::max<std::int64_t>(0, used.outputTokens - b.outputTokens);
    batchesUsed_.knownCost = std::max(0.0, used.knownCost - b.knownCost);
    batchesUsed_.unknownCostAttempts = std::max(0, used.unknownCostAttempts - b.unknownCostAttempts);
    batchesOpen_ = open;
}

std::string SpendCount::including() const {
    std::lock_guard lock(m_);
    return includingLocked();
}

std::string SpendCount::includingLocked() const {
    if (reserved_.requestsSent > 0) return "a request that is still on its way";
    return batchesOpen_.requestsSent > 0 ? kBatchStillOpen : "";
}

BudgetLedger SpendCount::booked() const {
    std::lock_guard lock(m_);
    return booked_;
}

std::optional<OverCapRequest> SpendCount::holdBatch(const BudgetLimits& l, const BudgetTotals& worst) {
    std::lock_guard lock(m_);
    const BudgetTotals t = totalsLocked();
    const std::int64_t used = t.inputTokens + t.outputTokens, more = worst.inputTokens + worst.outputTokens;
    if (l.maxRequests > 0 && t.requestsSent + worst.requestsSent > l.maxRequests)
        return OverCapRequest{BudgetDimension::Requests, double(l.maxRequests), double(t.requestsSent), double(worst.requestsSent), 0, {}};
    if (l.maxTotalTokens > 0 && used + more > l.maxTotalTokens)
        return OverCapRequest{BudgetDimension::TotalTokens, double(l.maxTotalTokens), double(used), double(more), 0, {}};
    if (l.maxCost > 0 && worst.unknownCostAttempts > 0) return OverCapRequest{BudgetDimension::Cost, l.maxCost, t.knownCost, 0, 0, kThisCostUnknown};
    if (l.maxCost > 0 && t.unknownCostAttempts > 0)
        return OverCapRequest{BudgetDimension::Cost, l.maxCost, t.knownCost, 0, 0, batchesOpen_.unknownCostAttempts > 0 ? kOpenBatchCostUnknown : kEarlierCostUnknown};
    if (l.maxCost > 0 && t.knownCost + worst.knownCost > l.maxCost)
        return OverCapRequest{BudgetDimension::Cost, l.maxCost, t.knownCost, worst.knownCost, 0, {}};
    addTotals(batchesOpen_, worst);
    return std::nullopt;
}

void addTotals(BudgetTotals& to, const BudgetTotals& more) {
    to.requestsSent += more.requestsSent;
    to.inputTokens += more.inputTokens;
    to.outputTokens += more.outputTokens;
    to.knownCost += more.knownCost;
    to.unknownCostAttempts += more.unknownCostAttempts;
}

void BudgetedProvider::releaseReservationLocked() {
    if (!reservation_) return;
    auto& all = count_->reserved_;
    all.requestsSent -= reservation_->requestsSent;
    all.inputTokens -= reservation_->inputTokens;
    all.outputTokens -= reservation_->outputTokens;
    all.unknownCostAttempts -= reservation_->unknownCostAttempts;
    all.knownCost = all.requestsSent > 0 ? all.knownCost - reservation_->knownCost : 0;  // no rounding rest
    reservation_.reset();
}

// MG-1369: until when the last reading of this place asks to wait before this request (contracts/header-pace.md). Sleeps nothing.
std::optional<ProviderFailure> BudgetedProvider::headerPace(const StructuredRequest& req, const std::string& model, const std::string& place, Pace& p) {
    const auto known = rateLimitPlace_ && place.empty() ? std::nullopt : rateLimits_->get(place);
    if (!known) return std::nullopt;
    if (known->noHeaders) {
        p.source = "none(no headers)";
        return std::nullopt;
    }
    const RateLimitReading& r = known->reading;
    const std::int64_t now = clock_.nowMs();
    bool noReset = false;
    const auto until = [&](bool tooLittle, const std::optional<std::int64_t>& resetIn) -> std::int64_t {
        if (!tooLittle) return -1;
        if (!resetIn) noReset = true;
        return resetIn && known->atMs + *resetIn > now ? known->atMs + *resetIn : -1;
    };
    const PreflightEstimate worst = preflightEstimate(req, prices_, model);
    const std::int64_t requests = until(r.requestsRemaining && *r.requestsRemaining == 0, r.requestsResetInMs);
    const std::int64_t tokens = until(r.tokensRemaining && *r.tokensRemaining < worst.inputTokens + worst.outputTokens, r.tokensResetInMs);
    p.untilMs = std::max(requests, tokens);
    if (p.untilMs < 0) {
        if (!r.unreadable.empty()) {
            p.source = "none(unreadable: ";
            for (std::size_t i = 0; i < r.unreadable.size(); ++i) p.source += (i ? ", " : "") + r.unreadable[i];
            p.source += ")";
        } else if (noReset) {
            p.source = "none(no reset time)";
        }
        return std::nullopt;
    }
    p.source = requests >= 0 && tokens >= 0 ? "requests+tokens" : requests >= 0 ? "requests" : "tokens";
    const std::int64_t wait = p.untilMs - now, longest = policy_ ? policy_->maxRetryWaitMs : limits_.maxRetryWaitMs;
    const bool pastTheRun = limits_.maxDurationMs > 0 && now - startMs_ + wait > limits_.maxDurationMs;
    if (wait <= longest && !pastTheRun) return std::nullopt;
    return makeFailure(FailureKind::LimitExceeded, kPaceHeaderCode,
                       std::string(requests >= 0 ? "the provider takes no further request" : "the provider has too few tokens left for this request") + " for " +
                           seconds(wait) + ", longer than " + (pastTheRun ? "the remaining session time" : "the longest wait for a request (" + seconds(longest) + ")") +
                           "; nothing was sent",
                       0, static_cast<int>(std::min<std::int64_t>(wait, 2147483647)));
}

std::optional<ProviderFailure> BudgetedProvider::pace(std::int64_t* waited, std::int64_t* local) {
    *waited = 0;
    *local = 0;
    // MG-1363: an arm that holds after a 429 waits out the recorded retry-after before its next send.
    if (holdUntilMs_ >= 0) {
        const std::int64_t now = clock_.nowMs();
        const std::int64_t hold = holdUntilMs_ - now;
        if (hold > 0) {
            if (limits_.maxDurationMs > 0 && now - startMs_ + hold > limits_.maxDurationMs)
                return makeFailure(FailureKind::LimitExceeded, "budget.pace",
                                   "the provider's rate limit asks for a wait of " + seconds(hold) + ", longer than the remaining session time; nothing was sent");
            // MG-4822: a wait longer than the policy's longest retry wait is not sat out; the hold stays for the send after it.
            const int longest = policy_ ? policy_->maxRetryWaitMs : limits_.maxRetryWaitMs;
            if (hold > longest)
                return makeFailure(FailureKind::LimitExceeded, kRateLimitWaitCode,
                                   "the provider asked to wait after too many requests; " + seconds(hold) + " are left, longer than the longest wait for a request (" +
                                       seconds(longest) + "); nothing was sent",
                                   0, static_cast<int>(std::min<std::int64_t>(hold, 2147483647)));
            // A cancelled wait keeps the hold: the next send waits out what is left of it.
            // The last look: a cancel that came as the wait ended sends nothing either.
            waitingUntilMs_ = holdUntilMs_.load();
            const bool over = clock_.sleepMs(hold, cancelled_) && !cancelled_;
            waitingUntilMs_ = -1;
            if (!over)
                return makeFailure(FailureKind::Cancelled, "budget.cancelled", "cancelled while waiting out a rate limit; nothing was sent");
            *waited = hold;
        }
        holdUntilMs_ = -1;
    }
    if (limits_.requestsPerMinute <= 0) return std::nullopt;
    const auto now = clock_.nowMs();
    while (!sendTimes_.empty() && sendTimes_.front() <= now - 60000) sendTimes_.pop_front();
    if (static_cast<int>(sendTimes_.size()) < limits_.requestsPerMinute) return std::nullopt;
    const std::int64_t wait = sendTimes_.front() + 60000 - now;
    const std::int64_t held = *waited;
    if (limits_.maxDurationMs > 0 && now - startMs_ + wait > limits_.maxDurationMs)
        return makeFailure(FailureKind::LimitExceeded, "budget.pace",
                           "the requests-per-minute pace needs a wait of " + seconds(wait) + ", longer than the remaining session time; nothing was sent");
    if (!clock_.sleepMs(wait, cancelled_)) return makeFailure(FailureKind::Cancelled, "budget.cancelled", "cancelled while pacing; nothing was sent");
    *waited = held + wait;
    *local = wait;
    return std::nullopt;
}

void BudgetedProvider::recordResult(const StructuredRequest& req, const std::string& priced, int retryIndex, bool approved, std::int64_t waited,
                                    const StructuredResponse& r, bool approvedUnpriced, const Pace& pace) {
    // MG-4969: another model answered, and it has no price here or its name is missing: its cost can't be known.
    const std::string planned = pricingModel(req, nullptr);
    const std::string billed = billedModel(prices_, planned, r.model);
    // MG-4842: so is the cost of an answer to a prompt that turned out longer than the price of its model goes (Claude Haiku 5.5).
    const CostEstimate atName = r.usage.reported ? estimateCost(r.usage, prices_, billed) : CostEstimate{};
    const bool tooLong = !r.model.empty() && atName.reason == kLongPromptReason;
    const bool priceUnknown = r.usage.reported && !planned.empty() &&
                              (r.model.empty() ? expectName_ || !learnedModel_.empty() : tooLong || (billed != planned && !atName.known));
    std::string model = priceUnknown || billed == planned ? planned : priced;
    std::optional<PreflightEstimate> held;
    std::optional<AnswerWorstCase> worst;
    if (!r.usage.reported) {  // MG-5268: the higher price of the two models, never less than was held
        const std::string asked = planned.empty() ? model : planned;
        held = preflightEstimate(req, prices_, asked);
        worst = worstCaseOfAnswer(*held, r.usage, prices_, asked, r.model);
        model = worst->model;
    }
    AttemptRecord a;
    a.retryIndex = retryIndex;
    a.model = model;
    a.approvedOverCap = approved;
    a.approvedUnpriced = approvedUnpriced;
    a.waitBeforeMs = waited;
    a.paceWaitMs = pace.waitedMs;
    a.paceSource = pace.source;
    std::optional<std::int64_t> aboveHeld;  // MG-5240: the booked amount when it is more than what was held
    const auto roundedUp = [](double amount) { return static_cast<std::int64_t>(std::ceil(std::min(amount, 1e12) * 1e6 - 1e-6)); };
    if (accountLabel_) a.account = accountLabel_();
    a.failureCode = r.ok ? std::string() : r.failure.code;
    a.sent = r.ok || r.usage.reported || !failedBeforeSending(r.failure);  // reported usage proves an answer
    a.usage = r.usage;
    a.usageReported = r.usage.reported;
    a.lateCancel = a.sent && !r.ok && r.failure.kind == FailureKind::Cancelled;  // MG-2648
    // MG-2648: stop reasons of sent attempts per call class (the request's role label, as the cap hits).
    if (a.sent) ledger_.recordStop(req.role, r.stopReason);
    if (!a.sent) {
        a.cost = {true, 0, {}, "not sent"};
    } else if (r.usage.reported) {
        a.chargedInput = r.usage.inputTokens + r.usage.cacheCreationInputTokens + r.usage.cacheReadInputTokens;
        a.chargedOutput = r.usage.outputTokens;
        a.cost = bookedCostOf(r.usage, prices_, model);
        if (priceUnknown) {  // what was held for the request stays booked, or what the counts cost when that is more
            const CostEstimate reserved = preflightEstimate(req, prices_, model).cost;
            const double used = a.cost.known ? a.cost.amount : 0.0;
            if (reserved.known && used > reserved.amount) aboveHeld = roundedUp(used);  // the request's cost record books the same amount
            if (reserved.known) a.cost.amount = std::max(reserved.amount, used);
            a.cost.known = reserved.known;
            a.cost.currency = reserved.currency;
            a.cost.reason = "cost unknown: " + (r.model.empty() ? std::string("the answer named no model") : tooLong ? std::string(kLongPromptReason) :
                                                "no price for " + r.model.substr(0, 60) + ", which answered") +
                            "; worst case counted; " + reserved.reason;
        }
    } else if (!r.ok && r.failure.httpStatus >= 400 && keyRingCostWithoutUsage(r.failure) == KeyRingCost::Release) {
        a.cost = {true, 0, {}, "error response (HTTP " + std::to_string(r.failure.httpStatus) + "), no usage reported; assumed not billed"};
    } else {
        a.chargedInput = worst->estimate.inputTokens;
        a.chargedOutput = worst->estimate.outputTokens;
        a.cost = worst->estimate.cost;
        if (a.cost.known && !req.cachePrefix) a.cost.reason = "estimate from user prices";
        if (a.cost.known && (!held->cost.known || a.cost.amount > held->cost.amount)) aboveHeld = roundedUp(a.cost.amount);
        a.cost.reason = worstCaseReason(*worst, r.model, a.cost.reason);
    }
    const bool sent = a.sent;
    if (r.failure.kind == FailureKind::LimitExceeded && !a.sent) a.limitText = withoutCountFilePath(r.failure.message);  // MG-4650: kept with the song
    if (count_) {
        std::lock_guard lock(count_->m_);
        releaseReservationLocked();
        count_->booked_.record(a);
    }
    ledger_.record(std::move(a));
    // MG-1337: the cost record observes what was decided above and changes nothing of it.
    if (spendRecorder_ && spendRecordFailure_.empty()) {
        SpendObservation o;
        o.request = &req;
        o.response = &r;
        o.model = model;
        o.retryIndex = retryIndex;
        o.sent = sent;
        o.mock = inner_.isMock() || r.isMock;
        o.priceUnknown = priceUnknown;
        if (auto t = spendTariffFromPrices(prices_, model); t.ok()) {
            o.worstMicros = spendWorstCaseMicros(req, t.value());
            o.tariff = std::move(t).take();
        }
        if (aboveHeld && o.worstMicros) o.worstMicros = std::max(*o.worstMicros, *aboveHeld);
        Status s = okStatus();
        try {
            s = spendRecorder_(o);
        } catch (const std::exception&) {
            s = Status::fail(kSpendRecordsWriteFailedCode, "the cost record could not be made");
        }
        if (!s.ok()) spendRecordFailure_ = s.error().code;
    }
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
    std::int64_t lookupMs = 0;     // MG-1356: the key lookups of every attempt, excluded from latency by the timers
    for (;;) {
        // MG-1337: no send without its cost record: after a failed record write nothing more is sent.
        if (!spendRecordFailure_.empty())
            return failedResponse(inner_, makeFailure(FailureKind::LimitExceeded, kSpendRecordsWriteFailedCode,
                                                      "a cost record of this run could not be written (" + spendRecordFailure_ +
                                                          "); no further request is sent in this run; nothing was sent"));
        const std::string model = pricingModel(req, nullptr);
        auto refuse = [&](ProviderFailure f) {
            auto r = failedResponse(inner_, std::move(f));
            r.credentialReadMs = lookupMs;
            recordResult(req, model, retry, false, waitBefore, r, false, Pace{});
            return r;
        };
        if (cancelled_) return refuse(makeFailure(FailureKind::Cancelled, "budget.cancelled", "cancelled before request; nothing was sent"));
        // MG-1337 FR-016: with cost records on, a price that whole micro-USD cannot hold is refused before the send.
        if (spendRecorder_)
            if (const auto t = spendTariffFromPrices(prices_, model); !t.ok() && t.error().code == kSpendTariffNotExactCode)
                return refuse(makeFailure(FailureKind::InvalidRequest, t.error().code, t.error().message + "; nothing was sent"));
        bool approved = false;
        bool approvedUnpriced = false;
        if (auto f = preflight(req, model, retry, &approved, &approvedUnpriced)) return refuse(*f);
        Pace asked;  // MG-1369: looked at before any wait, so a wait that is too long is refused at once
        std::string place;
        if (limits_.paceFromHeaders) {
            const auto from = std::chrono::steady_clock::now();
            if (rateLimitPlace_) place = rateLimitPlace_(req.model.empty() ? defaultModel_ : req.model);
            lookupMs += std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - from).count();
            if (auto f = headerPace(req, model, place, asked)) return refuse(*f);
        }
        std::int64_t paced = 0, local = 0;
        if (auto f = pace(&paced, &local)) return refuse(*f);
        const std::int64_t rest = asked.untilMs < 0 ? 0 : asked.untilMs - clock_.nowMs();  // the longer of the two waits counts
        if (rest > 0) {
            waitingUntilMs_ = asked.untilMs;
            const bool over = clock_.sleepMs(rest, cancelled_) && !cancelled_;
            waitingUntilMs_ = -1;
            if (!over) return refuse(makeFailure(FailureKind::Cancelled, "budget.cancelled", "cancelled while waiting for the provider's rate limit; nothing was sent"));
            paced += rest;
        } else if (asked.untilMs >= 0) {
            asked.source.clear();  // another wait was longer
        }
        if (limits_.paceFromHeaders && local > 0) asked.source = rest > 0 ? "local+" + asked.source : "local";
        asked.waitedMs = asked.source.empty() ? 0 : (limits_.paceFromHeaders ? local : 0) + std::max<std::int64_t>(rest, 0);
        waitBefore += paced;
        if ((retry > 0 || paced > 0 || approved || approvedUnpriced) && req.askToSend && req.askToSend(SendAsk::WhenAllowed) != SendAnswer::Yes)  // MG-4749: paused or cancelled during the wait or the question
            return refuse(makeFailure(FailureKind::Cancelled, "budget.cancelled", "the run was stopped during the wait; nothing more was sent"));
        if (auto f = refusedAtLast(req)) return refuse(std::move(*f));
        auto r = inner_.send(req);
        lookupMs += r.credentialReadMs;
        r.credentialReadMs = lookupMs;
        recordResult(req, pricingModel(req, &r), retry, approved, waitBefore, r, approvedUnpriced, asked);
        if (limits_.paceFromHeaders && ledger_.attempts().back().sent) {  // MG-1369
            if (r.rateLimit) rateLimits_->put(!rateLimitPlace_ || r.rateLimit->place.empty() ? place : r.rateLimit->place, *r.rateLimit, clock_.nowMs());
            else if (!rateLimitPlace_ || !place.empty()) rateLimits_->noHeaders(place);
        }
        if (r.ok && !r.model.empty()) learnedModel_ = r.model;
        if (ledger_.attempts().back().sent) sendTimes_.push_back(clock_.nowMs());
        if (r.ok) return r;
        // MG-177: one retry loop; the policy decides (default: MG-176 rate-limit-only behaviour).
        RetryDecision decision;
        if (limits_.paceFromHeaders && r.failure.kind == FailureKind::RateLimited)  // MG-1369: the call ends here; never a second send
            decision.note = (r.failure.retryAfterMs >= 0 ? "; the provider asks to wait " + seconds(r.failure.retryAfterMs) + ", try again after that"
                                                         : std::string("; the provider named no time to wait")) + "; not sent again";
        else
            decision = decideRetry(policy, r.failure, retry, retryWaited);
        if (!decision.retry) {
            // MG-1363: an arm that holds after a 429 records the wait on the attempt and holds its next send; no resend.
            if (policy.holdNextAfterRateLimit && r.failure.kind == FailureKind::RateLimited && ledger_.attempts().back().sent) {
                const std::int64_t armWait = std::max<std::int64_t>(0, r.failure.retryAfterMs);
                ledger_.markArmWait(armWait, r.failure.retryAfterMs >= 0);
                holdUntilMs_ = clock_.nowMs() + armWait;
            }
            r.failure.message += decision.note;
            // MG-2354: a sent request that may have been processed is held for the person (never repeated here).
            if (ledger_.attempts().back().sent && possiblyProcessed(r.failure)) {
                r.failure.held = true;
                r.failure.message += kHeldSuffix;
            }
            return r;
        }
        ++retry;
        retryWaited += decision.waitMs;
        waitBefore = decision.waitMs;
        if (!clock_.sleepMs(decision.waitMs, cancelled_))
            return refuse(makeFailure(FailureKind::Cancelled, "budget.cancelled", "cancelled while waiting to retry a rate limit; nothing more was sent"));
    }
}

Status checkDeadline(std::int64_t nowMillis, std::int64_t requestTimeoutMs, std::int64_t campaignEndMillis) {
    if (nowMillis >= campaignEndMillis)
        return Status::fail("budget.campaign_ended", "the campaign end time has passed; no request is sent");
    const std::int64_t timeout = requestTimeoutMs < 0 ? 0 : requestTimeoutMs;
    if (timeout > campaignEndMillis - nowMillis)
        return Status::fail("budget.deadline_after_end", "the request's deadline would end after the campaign end time; nothing was sent");
    return okStatus();
}

}  // namespace mg::ai
