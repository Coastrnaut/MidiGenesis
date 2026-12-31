// MG-1375: preflight estimate overruns of a budget session (estimate_overrun.h).
#include "midigenesis/workspace/estimate_overrun.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace mg::ws {

namespace {

bool comparable(const ProviderAttemptRecord& a) {
    return a.dispatched && a.usageKnown && (a.state == AttemptState::Completed || a.state == AttemptState::FailedSent);
}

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

}  // namespace

OverrunReport estimateOverruns(const std::vector<ProviderAttemptRecord>& attempts) {
    OverrunReport r;
    for (const auto& a : attempts) {
        if (!comparable(a)) {
            ++r.notComparable;
            continue;
        }
        ++r.input.comparable;
        ++r.output.comparable;
        const std::int64_t inExcess = a.inputTokens.value_or(0) - (a.reservedInputTokens + a.retainedContextTokens);
        const std::int64_t outExcess = a.outputTokens.value_or(0) - a.reservedOutputTokens;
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

}  // namespace mg::ws
