// MG-749 (R6-162): explanation consistency. See include/midigenesis/orchestration/critique_check_consistency.h and
// specs/749-mg-749-explanation-consistency-across-seeds-and-repeats/plan.md D1-D6.
#include "midigenesis/orchestration/critique_check_consistency.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <tuple>

#include "midigenesis/analysis/localization.h"
#include "midigenesis/core/random.h"
#include "midigenesis/orchestration/critique_check_guard.h"
#include "midigenesis/orchestration/independent_critic.h"

namespace mg::orch {

namespace {

using Key = std::tuple<std::string, std::string, int, int, int>;
Key keyOf(const ConsistencySlice& s) { return {s.metric, s.kind, s.bar, s.bars, s.track}; }

std::string fmt3(double v) {
    char b[32];
    std::snprintf(b, sizeof b, "%.3f", v);
    return b;
}

Json findingsJson(const CriticReport& r) {
    Json a = Json::array();
    for (const auto& f : r.findings) {
        Json o = Json::object();
        o["id"] = f.id;
        o["metric"] = f.metric;
        o["kind"] = f.kind;
        o["bar"] = f.bar;
        o["bars"] = f.bars;
        o["track"] = f.trackIndex;
        o["value"] = f.value;
        o["deviation"] = f.deviation;
        a.push(o);
    }
    return a;
}

// The mock commentary of a critic report under one mock seed (plan D4): one sentence per finding in one of two forms,
// sentence order shuffled. Wording and order change with the seed; the facts do not.
std::string mockText(const CriticReport& r, std::uint64_t mockSeed) {
    RandomStream rng = RandomStream(mockSeed).substream("critique_consistency.mock");
    std::vector<std::string> sentences;
    for (const auto& f : r.findings) {
        const int last = f.bar + std::max(1, f.bars) - 1;
        std::string place = last == f.bar ? "bar " + std::to_string(f.bar) : "bars " + std::to_string(f.bar) + "-" + std::to_string(last);
        if (f.trackIndex >= 0) place += " on track " + f.track;
        if (rng.below(2) == 0) sentences.push_back(f.metric + " is " + fmt3(f.value) + " in " + place + ".");
        else sentences.push_back("In " + place + ", " + f.metric + " is " + fmt3(f.value) + ".");
    }
    rng.shuffle(sentences);
    std::string text;
    for (const auto& s : sentences) text += (text.empty() ? "" : " ") + s;
    return text;
}

std::vector<std::string> statementMap(const Composition& score, const CriticReport& r, std::uint64_t mockSeed) {
    const std::string text = mockText(r, mockSeed);
    const CritiqueCheck c = checkCritique(text, critiqueFactsFromScore(score, r));
    std::vector<std::string> map;
    for (std::size_t i = 0; i < c.statements.size() && i < c.matches.size(); ++i) {
        const auto& st = c.statements[i];
        if (st.metric.empty()) continue;
        const std::string bars = st.locator.bars ? std::to_string(st.locator.bars->first) + "-" + std::to_string(st.locator.bars->second) : "";
        map.push_back(st.metric + "|" + bars + "|" + st.locator.track + "|" + c.matches[i].label);
    }
    std::sort(map.begin(), map.end());
    return map;
}

}  // namespace

PairComparison compareSlices(const std::vector<ConsistencySlice>& a, const std::vector<ConsistencySlice>& b, double precision) {
    std::map<Key, const ConsistencySlice*> bi;
    for (const auto& s : b) bi.emplace(keyOf(s), &s);
    std::map<std::string, MetricCounts> per;
    for (const auto& s : a) {
        auto& m = per[s.metric];
        m.metric = s.metric;
        auto it = bi.find(keyOf(s));
        if (it == bi.end() || !s.known || !it->second->known) continue;
        if (std::abs(s.value - it->second->value) > precision + 1e-12) continue;
        ++m.unchanged;
        if (s.flagged != it->second->flagged) ++m.flips;
    }
    PairComparison p;
    for (auto& [id, m] : per) {
        p.unchanged += m.unchanged;
        p.flips += m.flips;
        p.perMetric.push_back(m);
    }
    return p;
}

std::vector<ConsistencySlice> criticSlices(const Composition& score, const std::vector<std::string>& metrics, double threshold) {
    std::vector<ConsistencySlice> out;
    for (const auto& id : metrics.empty() ? defaultCriticMetrics() : metrics) {
        analysis::LocalizationOptions o;
        o.flagThreshold = threshold;
        auto loc = analysis::localizeMetric(score, id, o);
        if (!loc.ok()) continue;
        std::vector<bool> flagged(loc->slices.size(), false);
        for (const auto& f : loc->flagged) flagged[f.slice] = true;
        for (std::size_t i = 0; i < loc->slices.size(); ++i) {
            const auto& s = loc->slices[i];
            out.push_back({id, analysis::sliceKindName(s.kind), s.startBar + 1, std::max(1, s.endBar - s.startBar),
                           s.kind == analysis::SliceKind::Track ? s.track : -1, !s.unknown, s.value, flagged[i]});
        }
    }
    return out;
}

PairComparison compareScores(const Composition& a, const Composition& b) { return compareSlices(criticSlices(a), criticSlices(b)); }

std::vector<ReclassifiedBar> reclassifiedBars(const Composition& before, const Composition& after, double precision) {
    std::vector<ReclassifiedBar> out;
    std::vector<std::string> ids = defaultCriticMetrics();
    std::sort(ids.begin(), ids.end());
    for (const auto& id : ids) {
        analysis::LocalizationOptions o;
        o.flagThreshold = kConsistencyThreshold;
        o.kinds = {analysis::SliceKind::Bar};
        auto a = analysis::localizeMetric(before, id, o);
        auto b = analysis::localizeMetric(after, id, o);
        if (!a.ok() || !b.ok() || !a->typicalBar || !b->typicalBar) continue;
        auto flags = [](const analysis::MetricLocalization& l) {
            std::vector<bool> f(l.slices.size(), false);
            for (const auto& x : l.flagged) f[x.slice] = true;
            return f;
        };
        const auto fa = flags(a.value()), fb = flags(b.value());
        std::map<int, std::size_t> byBar;  // start bar -> slice index in `after`
        for (std::size_t j = 0; j < b->slices.size(); ++j)
            if (b->slices[j].kind == analysis::SliceKind::Bar) byBar.emplace(b->slices[j].startBar, j);
        for (std::size_t i = 0; i < a->slices.size(); ++i) {
            const auto& s = a->slices[i];
            if (s.kind != analysis::SliceKind::Bar) continue;
            auto it = byBar.find(s.startBar);
            if (it == byBar.end()) continue;
            const auto& t = b->slices[it->second];
            if (s.unknown || t.unknown || std::abs(s.value - t.value) > precision + 1e-12 || fa[i] == fb[it->second]) continue;
            char text[160];
            std::snprintf(text, sizeof text, "local value unchanged; the song reference moved from %.4f to %.4f", *a->typicalBar, *b->typicalBar);
            out.push_back({id, s.startBar + 1, s.value, *a->typicalBar, *b->typicalBar, fa[i], fb[it->second], text});
        }
    }
    return out;
}

RepeatIdentity repeatIdentity(const Composition& score) {
    CriticInput in;
    in.score = score;
    const CriticReport r1 = critique(in), r2 = critique(in);  // offline: no provider in the context
    RepeatIdentity r;
    const Json f1 = findingsJson(r1), f2 = findingsJson(r2);
    for (std::size_t i = 0; i < std::max(f1.size(), f2.size()); ++i)
        if (i >= f1.size() || i >= f2.size() || f1.asArray()[i].dump() != f2.asArray()[i].dump()) {
            r.identical = false;
            r.firstDifference = "finding " + std::to_string(i);
            return r;
        }
    if (statementMap(score, r1, 1) != statementMap(score, r2, 1)) {
        r.identical = false;
        r.firstDifference = "statement_map";
    }
    return r;
}

std::vector<std::string> mockStatementMap(const Composition& score, std::uint64_t mockSeed) {
    CriticInput in;
    in.score = score;
    return statementMap(score, critique(in), mockSeed);
}

MockStability mockMapStability(const Composition& score) {
    CriticInput in;
    in.score = score;
    const CriticReport r = critique(in);
    MockStability m;
    std::vector<std::string> first;
    for (std::uint64_t s = 1; s <= 5; ++s) {
        m.seeds.push_back(s);
        auto map = statementMap(score, r, s);
        if (s == 1) first = map;
        else if (map != first) ++m.mapsDiffering;
    }
    return m;
}

Json pairComparisonJson(const PairComparison& p) {
    Json o = Json::object();
    o["unchanged"] = p.unchanged;
    o["flips"] = p.flips;
    o["rate"] = p.unchanged ? Json(std::round(1e6 * p.flips / p.unchanged) / 1e6) : Json();
    Json pm = Json::array();
    for (const auto& m : p.perMetric) {
        Json x = Json::object();
        x["metric"] = m.metric;
        x["unchanged"] = m.unchanged;
        x["flips"] = m.flips;
        pm.push(x);
    }
    o["per_metric"] = pm;
    return o;
}

Json repeatIdentityJson(const RepeatIdentity& r) {
    Json o = Json::object();
    o["identical"] = r.identical;
    o["first_difference"] = r.firstDifference.empty() ? Json() : Json(r.firstDifference);
    return o;
}

Json mockStabilityJson(const MockStability& m) {
    Json o = Json::object();
    o["label"] = "mock";
    o["cost_usd"] = 0.0;
    Json s = Json::array();
    for (auto x : m.seeds) s.push(Json(static_cast<std::int64_t>(x)));
    o["seeds"] = s;
    o["maps_differing"] = m.mapsDiffering;
    return o;
}

}  // namespace mg::orch
