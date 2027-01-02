// MG-2630: the per-leap response report (see include/midigenesis/analysis/leap_response.h). The two rules repeat the
// registered metrics' own loops (src/analysis/analysis.cpp melody.leap_recovery, src/analysis/metric_interval.cpp
// interval.gap_fill); leap_response_check compares every share with registryReport() on the reference songs.
#include "midigenesis/analysis/leap_response.h"

#include <cmath>
#include <cstdlib>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/metric_registry.h"

namespace mg::analysis {
namespace {

const MetricValue* findValue(const std::vector<MetricValue>& all, std::string_view id) {
    for (const auto& v : all)
        if (v.id == id) return &v;
    return nullptr;
}

Json optNumber(const std::optional<double>& v) { return v ? Json(*v) : Json(); }

}  // namespace

LeapReport leapResponses(const Composition& c) {
    LeapReport out;
    const auto line = melodyNotes(c);
    std::vector<int> iv;
    for (std::size_t i = 1; i < line.size(); ++i) iv.push_back(line[i].pitch - line[i - 1].pitch);
    if (line.empty()) out.reason = "no melody line (" + melodySource(c).note + ")";

    LeapRuleSummary rec, gap;
    rec.metric = "melody.leap_recovery";
    gap.metric = "interval.gap_fill";
    for (std::size_t k = 0; k < iv.size(); ++k) {
        if (std::abs(iv[k]) < 5) continue;
        LeapResponse l;
        l.index = k;
        l.position = c.timeMap.positionAt(line[k].start);
        l.interval = iv[k];
        // Immediate recovery: every leap qualifies; answered by a contrary step (|iv| <= 2) at once.
        l.recovery.qualified = true;
        if (k + 1 < iv.size() && std::abs(iv[k + 1]) <= 2 && iv[k + 1] * iv[k] < 0) {
            l.recovery.answered = true;
            l.recovery.step = 1;
        }
        // Gap fill: qualifies when an interval follows; half the gap filled by contrary motion within 1..3 intervals.
        if (k + 1 < iv.size()) {
            l.gapFill.qualified = true;
            const int sgn = iv[k] > 0 ? 1 : -1;
            int cum = 0;
            for (std::size_t m = k + 1; m <= k + 3 && m < iv.size(); ++m) {
                cum += -sgn * iv[m];
                if (2 * cum >= std::abs(iv[k])) {
                    l.gapFill.answered = true;
                    l.gapFill.step = static_cast<int>(m - k);
                    break;
                }
            }
        }
        ++out.leapsTotal;
        for (auto* r : {&rec, &gap}) ++r->leaps;
        for (auto [r, j] : {std::pair{&rec, &l.recovery}, std::pair{&gap, &l.gapFill}}) {
            if (!j->qualified) continue;
            ++r->qualified;
            if (!j->answered) continue;
            ++r->answered;
            if (j->step == 1) ++r->answeredAtOnce;
            else ++r->answeredLate;
        }
        if (out.leaps.size() < kMaxListedLeaps) out.leaps.push_back(l);
    }
    // Per rule unknown exactly when the registered metric is unknown, with its reason.
    const auto all = computeAllMetrics(c);
    for (auto* r : {&rec, &gap}) {
        const MetricValue* v = findValue(all, r->metric);
        r->unknown = !v || v->unknown || !std::isfinite(v->value);
        if (r->leaps > 0) r->coverage = static_cast<double>(r->qualified) / static_cast<double>(r->leaps);
        if (!r->unknown && r->qualified > 0) r->share = static_cast<double>(r->answered) / static_cast<double>(r->qualified);
        if (line.empty()) r->reason = out.reason;  // FR-009: no melody line is the reason, not a melody without leaps
        else if (r->leaps == 0) r->reason = "no leaps";
        else if (r->unknown) r->reason = v ? v->explanation : "not registered";
        else if (!r->share) r->reason = "no qualified leap";
    }
    out.rules = {rec, gap};
    return out;
}

Json leapReportToJson(const LeapReport& r) {
    Json j = Json::object();
    j["schema"] = kLeapReportSchema;
    j["interpretation"] = kMetricInterpretation;
    if (!r.reason.empty()) j["reason"] = r.reason;
    j["leaps_total"] = Json(static_cast<std::uint64_t>(r.leapsTotal));
    j["leaps_listed"] = Json(static_cast<std::uint64_t>(r.leaps.size()));
    auto judgement = [](const LeapRuleJudgement& x) {
        Json e = Json::object();
        e["qualified"] = x.qualified;
        e["answered"] = x.answered;
        e["step"] = x.step ? Json(*x.step) : Json();
        return e;
    };
    Json ls = Json::array();
    for (const auto& l : r.leaps) {
        Json e = Json::object();
        e["index"] = Json(static_cast<std::uint64_t>(l.index));
        e["position"] = formatPosition(l.position);
        e["interval"] = l.interval;
        e["direction"] = l.interval > 0 ? "up" : "down";
        e["recovery"] = judgement(l.recovery);
        e["gap_fill"] = judgement(l.gapFill);
        ls.push(std::move(e));
    }
    j["leaps"] = std::move(ls);
    Json rs = Json::array();
    for (const auto& x : r.rules) {
        Json e = Json::object();
        e["metric"] = x.metric;
        e["leaps"] = Json(static_cast<std::uint64_t>(x.leaps));
        e["qualified"] = Json(static_cast<std::uint64_t>(x.qualified));
        e["coverage"] = optNumber(x.coverage);
        e["answered"] = Json(static_cast<std::uint64_t>(x.answered));
        e["answered_at_once"] = Json(static_cast<std::uint64_t>(x.answeredAtOnce));
        e["answered_late"] = Json(static_cast<std::uint64_t>(x.answeredLate));
        e["share"] = optNumber(x.share);
        e["unknown"] = x.unknown;
        if (!x.reason.empty()) e["reason"] = x.reason;
        rs.push(std::move(e));
    }
    j["rules"] = std::move(rs);
    return j;
}

}  // namespace mg::analysis
