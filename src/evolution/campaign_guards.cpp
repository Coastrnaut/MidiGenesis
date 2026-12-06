// MG-671 (R6-012) recurrence ceilings and guards on campaigns. Pure C++20 (no Qt, no network).
#include "midigenesis/evolution/campaign_guards.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <utility>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/evolution/melody_guards.h"

namespace mg::evo {

namespace {
// One window: the four pitches and the three onset gaps (in sixteenth-note grid steps) inside the window.
using WindowKey = std::pair<std::array<int, 4>, std::array<long long, 3>>;

std::vector<analysis::MetricValue> guardValues(const std::vector<analysis::MetricResult>& metrics) {
    std::vector<analysis::MetricValue> out;
    for (const auto& m : metrics) {
        if (m.id != "melody.interval_entropy" && m.id != "melody.stepwise_ratio" && m.id != "melody.range_usage") continue;
        analysis::MetricValue v;
        v.id = m.id;
        v.raw = m.value;
        v.value = m.value;
        v.confidence = m.confidence;
        v.unknown = m.unknown;
        out.push_back(v);
    }
    return out;
}

Json recurrenceValue(const ExactRecurrence& r) { return r.known ? Json(r.value) : Json(); }
}  // namespace

ExactRecurrence exactRecurrenceOfLine(const std::vector<Note>& line, int ppq) {
    ExactRecurrence r;
    if (line.size() < kExactRecurrenceWindow) return r;
    std::map<WindowKey, std::size_t> counts;
    std::vector<WindowKey> keys;
    const double step = std::max(1, ppq / 4);
    auto grid = [step](Tick t) { return std::llround(static_cast<double>(t) / step); };
    for (std::size_t i = 0; i + kExactRecurrenceWindow <= line.size(); ++i) {
        WindowKey k;
        for (std::size_t j = 0; j < 4; ++j) {
            k.first[j] = line[i + j].pitch;
            if (j < 3) k.second[j] = grid(line[i + j + 1].start) - grid(line[i + j].start);
        }
        ++counts[k];
        keys.push_back(k);
    }
    r.known = true;
    r.windows = keys.size();
    for (const auto& k : keys)
        if (counts[k] > 1) ++r.recurring;
    r.value = static_cast<double>(r.recurring) / static_cast<double>(r.windows);
    return r;
}

ExactRecurrence exactRecurrence(const Composition& c) { return exactRecurrenceOfLine(analysis::melodyNotes(c), c.timeMap.ppq()); }

Result<std::optional<double>> parseThemeCeiling(const Json& theme, const std::string& where) {
    using R = Result<std::optional<double>>;
    if (theme.isNull()) return std::optional<double>{};
    if (!theme.isObject()) return R::fail("campaign.bad_theme", where + ": 'theme' must be an object");
    const Json& v = theme["recurrenceCeiling"];
    if (v.isNull()) return std::optional<double>{};
    if (!v.isNumber()) return R::fail("campaign.bad_theme", where + ": theme.recurrenceCeiling must be a number in 0..1");
    const double d = v.asDouble();
    if (!std::isfinite(d) || d < 0.0 || d > 1.0) return R::fail("campaign.bad_theme", where + ": theme.recurrenceCeiling must be in 0..1");
    return std::optional<double>{d};
}

Json themeJson(double ceiling) {
    Json t = Json::object();
    t["recurrenceCeiling"] = ceiling;
    return t;
}

CampaignGuardVerdict campaignGuardVerdict(const Composition& c, const std::vector<analysis::MetricResult>& metrics, std::optional<double> ceiling) {
    CampaignGuardVerdict v;
    v.recurrence = exactRecurrence(c);
    if (ceiling && v.recurrence.known && v.recurrence.value > *ceiling) {
        v.overCeiling = true;
        v.codes.push_back(kRecurrenceCeilingCode);
    }
    const GuardReport hard = checkSongGuards(guardValues(metrics));
    for (const auto& code : hard.rejectCodes()) v.codes.push_back(code);
    v.flagged = !v.codes.empty();
    return v;
}

CampaignGuard::CampaignGuard(bool on, std::optional<double> ceiling, std::string ceilingSource)
    : on_(on), ceiling_(ceiling), source_(std::move(ceilingSource)) {}

std::function<double(const Composition&)> CampaignGuard::wrap(std::function<double(const std::vector<analysis::MetricResult>&)> composite) {
    return [this, composite = std::move(composite)](const Composition& c) {
        const auto metrics = analysis::computeMetrics(c);
        const std::size_t index = evaluations_++;
        const CampaignGuardVerdict v = campaignGuardVerdict(c, metrics, ceiling_);
        if (v.flagged) {
            ++total_;
            if (listed_.size() < kMaxFlaggedListed) listed_.push_back({index, v.recurrence, v.codes});
            if (on_) return kFlaggedScore;
        }
        return composite(metrics);
    };
}

Json CampaignGuard::toJson(const std::string& selectedId, const CampaignGuardVerdict& selected) const {
    Json g = Json::object();
    g["state"] = on_ ? "on" : "off";
    g["version"] = kCampaignGuardsVersion;
    g["melodyGuards"] = kMelodyGuardsVersion;
    g["ceiling"] = ceiling_ ? Json(*ceiling_) : Json();
    g["ceilingSource"] = ceiling_ ? source_ : std::string("none");
    if (!ceiling_) g["note"] = kNoCeilingNote;
    Json s = Json::object();
    s["id"] = selectedId;
    s["exactRecurrence"] = recurrenceValue(selected.recurrence);
    s["recurrenceKnown"] = selected.recurrence.known;
    s["overCeiling"] = selected.overCeiling;
    Json sc = Json::array();
    for (const auto& c : selected.codes) sc.push(c);
    s["codes"] = sc;
    g["selected"] = s;
    Json list = Json::array();
    for (const auto& f : listed_) {
        Json o = Json::object();
        o["evaluation"] = static_cast<std::uint64_t>(f.evaluation);
        o["exactRecurrence"] = recurrenceValue(f.recurrence);
        Json codes = Json::array();
        for (const auto& c : f.codes) codes.push(c);
        o["codes"] = codes;
        o["action"] = on_ ? "rejected" : "recorded";
        list.push(o);
    }
    g["flagged"] = list;
    g["flaggedTotal"] = static_cast<std::uint64_t>(total_);
    g["scoreNote"] = "flagged candidates score -1 inside the search when the guard is on; the bands are heuristic guards, not judgements of musical quality";
    return g;
}

}  // namespace mg::evo
