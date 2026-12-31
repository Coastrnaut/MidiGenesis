// MG-1375: preflight estimate overruns of a budget session (estimate_overrun.h).
#include "midigenesis/workspace/estimate_overrun.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace mg::ws {

namespace {

std::int64_t nearestRank(const std::vector<std::int64_t>& sorted, double p) {
    if (sorted.empty()) return 0;
    auto rank = static_cast<std::size_t>(std::ceil(p * static_cast<double>(sorted.size())));
    rank = std::clamp<std::size_t>(rank, 1, sorted.size());
    return sorted[rank - 1];
}

void finish(OverrunStats& s) {
    std::sort(s.sizes.begin(), s.sizes.end());
    s.overruns = static_cast<int>(s.sizes.size());
    if (s.sizes.empty()) return;
    s.largest = s.sizes.back();
    s.median = nearestRank(s.sizes, 0.5);
    s.p95 = nearestRank(s.sizes, 0.95);
    double sum = 0;
    for (auto v : s.sizes) sum += static_cast<double>(v);
    s.meanSize = sum / static_cast<double>(s.sizes.size());
}

Json statsJson(const OverrunStats& s) {
    Json j = Json::object();
    j["comparable"] = Json(static_cast<std::int64_t>(s.comparable));
    j["overruns"] = Json(static_cast<std::int64_t>(s.overruns));
    Json f = Json::object();
    f["overruns"] = Json(static_cast<std::int64_t>(s.overruns));
    f["comparable"] = Json(static_cast<std::int64_t>(s.comparable));
    f["percent"] = s.comparable > 0 ? Json(100.0 * s.overruns / s.comparable) : Json();
    j["frequency"] = f;
    Json sizes = Json::array();
    for (auto v : s.sizes) sizes.push(Json(v));
    j["sizes"] = sizes;
    const bool any = !s.sizes.empty();
    j["largest"] = any ? Json(s.largest) : Json();
    j["median"] = any ? Json(s.median) : Json();
    j["p95"] = any ? Json(s.p95) : Json();
    j["mean"] = any ? Json(s.meanSize) : Json();
    return j;
}

std::string tokens(std::int64_t n) { return std::to_string(n) + (n == 1 ? " token" : " tokens"); }

// One direction of a call that passed its estimate; empty when it didn't.
std::string overText(const char* what, std::int64_t estimate, std::int64_t used) {
    const std::int64_t more = used - estimate;
    if (more <= 0) return {};
    std::string s = std::string(what) + ": " + std::to_string(used) + " instead of " + tokens(estimate) + " (" + std::to_string(more) + " more";
    if (estimate > 0) {
        const double percent = 100.0 * static_cast<double>(more) / static_cast<double>(estimate);
        s += percent < 1 ? std::string(", less than 1%") : ", " + std::to_string(std::llround(percent)) + "%";
    }
    return s + ")";
}

std::string directionText(const char* what, const OverrunStats& s) {
    std::string out = std::string(what) + " was higher than estimated in " + std::to_string(s.overruns) + " of " + std::to_string(s.comparable) +
                      (s.comparable == 1 ? " call" : " calls");
    if (s.overruns == 1) out += ", by " + tokens(s.largest);
    if (s.overruns > 1)
        out += ": at most " + tokens(s.largest) + " more, half of them at most " + std::to_string(s.median) + ", 95% of them at most " + std::to_string(s.p95);
    return out + ".";
}

}  // namespace

std::optional<CallEstimate> callEstimate(const ProviderAttemptRecord& a) {
    if (!a.dispatched || !a.usageKnown || (a.state != AttemptState::Completed && a.state != AttemptState::FailedSent)) return std::nullopt;
    return CallEstimate{a.reservedInputTokens + a.retainedContextTokens, a.inputTokens.value_or(0), a.reservedOutputTokens, a.outputTokens.value_or(0)};
}

std::string callEstimateText(const std::optional<CallEstimate>& c) {
    if (!c) return "not known";
    const std::string in = overText("input", c->inputEstimate, c->inputUsed), out = overText("output", c->outputEstimate, c->outputUsed);
    if (in.empty() && out.empty()) return "no";
    return in + (in.empty() || out.empty() ? "" : "; ") + out;
}

OverrunReport estimateOverruns(const std::vector<ProviderAttemptRecord>& attempts) {
    OverrunReport r;
    for (const auto& a : attempts) {
        const auto c = callEstimate(a);
        if (!c) {
            ++r.notComparable;
            continue;
        }
        ++r.input.comparable;
        ++r.output.comparable;
        const std::int64_t inExcess = c->inputUsed - c->inputEstimate;
        const std::int64_t outExcess = c->outputUsed - c->outputEstimate;
        if (inExcess > 0) r.input.sizes.push_back(inExcess);
        if (outExcess > 0) r.output.sizes.push_back(outExcess);
    }
    finish(r.input);
    finish(r.output);
    return r;
}

Result<OverrunReport> estimateOverruns(ProviderBudgetLedger& ledger, std::string_view sessionLabel) {
    auto atts = ledger.attempts(sessionLabel);
    if (!atts.ok()) return atts.error();
    OverrunReport r = estimateOverruns(atts.value());
    r.sessionLabel = std::string(sessionLabel);
    return r;
}

Json overrunReportJson(const OverrunReport& r) {
    Json j = Json::object();
    j["schema"] = Json(kOverrunSchema);
    j["session"] = Json(r.sessionLabel);
    j["input"] = statsJson(r.input);
    j["output"] = statsJson(r.output);
    j["not_comparable"] = Json(static_cast<std::int64_t>(r.notComparable));
    return j;
}

std::string overrunText(const OverrunReport& r) {
    std::string s = r.input.comparable == 0 ? std::string("No call of this period can be compared with its estimate.")
                                            : directionText("Input", r.input) + " " + directionText("Output", r.output);
    if (r.notComparable == 1) s += " 1 call can't be compared: it is still open, was never sent, or its tokens were not reported.";
    if (r.notComparable > 1)
        s += " " + std::to_string(r.notComparable) + " calls can't be compared: they are still open, were never sent, or their tokens were not reported.";
    return s;
}

}  // namespace mg::ws
