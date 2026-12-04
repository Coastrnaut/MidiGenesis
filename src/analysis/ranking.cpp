// MG-274 multiobjective ranking (see ranking.h). Pareto dominance, repeated non-dominated sorting and crowding
// distance follow the standard definitions (Deb, Pratap, Agarwal and Meyarivan 2002, register S111); own
// implementation. The target-band objective is the MG-273 two-sided fit. Qt-free, deterministic.
#include "midigenesis/analysis/ranking.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <set>

namespace mg::analysis {

std::string senseName(ObjectiveSense s) {
    switch (s) {
        case ObjectiveSense::More: return "more";
        case ObjectiveSense::Less: return "less";
        case ObjectiveSense::Target: return "target";
    }
    return "more";
}

std::string unknownPolicyName(UnknownPolicy p) { return p == UnknownPolicy::Pessimistic ? "pessimistic" : "incomparable"; }

std::optional<double> objectiveValue(const Objective& o, const MetricValue* v) {
    if (!v || v->unknown || !std::isfinite(v->value)) return std::nullopt;
    const double x = std::min(1.0, std::max(0.0, v->value));
    switch (o.sense) {
        case ObjectiveSense::More: return x;
        case ObjectiveSense::Less: return 1.0 - x;
        case ObjectiveSense::Target: {
            if (x >= o.low && x <= o.high) return 1.0;
            const double d = x < o.low ? o.low - x : x - o.high;
            return std::max(0.0, 1.0 - d / std::max(0.1, o.high - o.low));
        }
    }
    return std::nullopt;
}

bool objectiveDominates(const std::vector<std::optional<double>>& a, const std::vector<std::optional<double>>& b, UnknownPolicy p) {
    if (a.size() != b.size()) return false;
    bool strict = false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if ((!a[i] || !b[i]) && p == UnknownPolicy::Incomparable) return false;
        const double x = a[i] ? *a[i] : -1.0;
        const double y = b[i] ? *b[i] : -1.0;
        if (x < y) return false;
        if (x > y) strict = true;
    }
    return strict;
}

namespace {
Result<RankingResult> bad(const std::string& why) { return Result<RankingResult>::fail("ranking.bad_options", why); }
}  // namespace

Result<RankingResult> rankCandidates(const std::vector<RankCandidate>& candidates, const RankingOptions& o) {
    if (o.objectives.empty()) return Result<RankingResult>::fail("ranking.no_objectives", "at least one objective is required");
    std::set<std::string> seen;
    for (const auto& obj : o.objectives) {
        if (!findMetricSpec(obj.metricId)) return Result<RankingResult>::fail("ranking.unknown_metric", "objective metric '" + obj.metricId + "' is not registered");
        if (!seen.insert(obj.metricId).second) return bad("duplicate objective metric '" + obj.metricId + "'");
        if (!std::isfinite(obj.weight) || obj.weight < 0.0) return bad("weight of '" + obj.metricId + "' must be finite and >= 0");
        if (obj.sense == ObjectiveSense::Target && !(obj.low >= 0.0 && obj.low <= obj.high && obj.high <= 1.0))
            return bad("target band of '" + obj.metricId + "' must satisfy 0 <= low <= high <= 1");
    }
    if (o.archiveSize == 0) return bad("archive size must be >= 1");
    if (!(o.archiveMinDistance >= 0.0) || !std::isfinite(o.archiveMinDistance)) return bad("archive minimum distance must be finite and >= 0");
    std::set<std::string> ids;
    for (const auto& c : candidates)
        if (!ids.insert(c.id).second) return bad("duplicate candidate id '" + c.id + "'");

    const std::size_t n = candidates.size(), m = o.objectives.size();
    RankingResult r;
    r.policy = o.unknownPolicy;
    r.note = "Fronts are sets of trade-offs between the chosen objectives; objective values measure closeness to the stated preference, "
             "not musical quality. Unknown values are " +
             std::string(o.unknownPolicy == UnknownPolicy::Incomparable ? "incomparable (never scored as 0)." : "ranked below every known value (pessimistic policy).");
    std::vector<RankedCandidate> rc(n);
    double weightSum = 0.0;
    for (const auto& obj : o.objectives) weightSum += obj.weight;
    for (std::size_t i = 0; i < n; ++i) {
        auto& x = rc[i];
        x.index = i;
        x.id = candidates[i].id;
        double ws = 0.0, known = 0.0;
        for (const auto& obj : o.objectives) {
            const MetricValue* mv = nullptr;
            for (const auto& v : candidates[i].metrics) if (v.id == obj.metricId) { mv = &v; break; }
            auto val = objectiveValue(obj, mv);
            x.objectiveValues.push_back(val);
            if (!val) { x.unknownObjectives.push_back(obj.metricId); continue; }
            if (obj.weight > 0.0) { ws += obj.weight * *val; known += obj.weight; }
        }
        if (known > 0.0) x.preferenceScore = ws / known;
        x.knownWeightShare = weightSum > 0.0 ? known / weightSum : 0.0;
    }
    // dominance matrix and dominated-by counts
    std::vector<std::vector<bool>> dom(n, std::vector<bool>(n, false));
    for (std::size_t i = 0; i < n; ++i)
        for (std::size_t j = 0; j < n; ++j)
            if (i != j && objectiveDominates(rc[i].objectiveValues, rc[j].objectiveValues, o.unknownPolicy)) { dom[i][j] = true; ++rc[j].dominatedBy; }
    // repeated non-dominated sorting
    std::vector<bool> placed(n, false);
    std::size_t left = n;
    while (left > 0) {
        std::vector<std::size_t> f;
        for (std::size_t i = 0; i < n; ++i) {
            if (placed[i]) continue;
            bool dominated = false;
            for (std::size_t j = 0; j < n && !dominated; ++j) dominated = !placed[j] && dom[j][i];
            if (!dominated) f.push_back(i);
        }
        for (auto i : f) { placed[i] = true; rc[i].front = static_cast<int>(r.fronts.size()); }
        left -= f.size();
        r.fronts.push_back(std::move(f));
    }
    // crowding distance per front, on the common scale
    const double inf = std::numeric_limits<double>::infinity();
    for (const auto& f : r.fronts) {
        for (std::size_t k = 0; k < m; ++k) {
            std::vector<std::size_t> mem;
            for (auto i : f) if (rc[i].objectiveValues[k]) mem.push_back(i);
            std::stable_sort(mem.begin(), mem.end(), [&](std::size_t a, std::size_t b) { return *rc[a].objectiveValues[k] < *rc[b].objectiveValues[k]; });
            if (mem.empty()) continue;
            rc[mem.front()].crowding = inf;
            rc[mem.back()].crowding = inf;
            for (std::size_t t = 1; t + 1 < mem.size(); ++t)
                if (!std::isinf(rc[mem[t]].crowding)) rc[mem[t]].crowding += *rc[mem[t + 1]].objectiveValues[k] - *rc[mem[t - 1]].objectiveValues[k];
        }
    }
    // order (kRankingOrder): front, preference score (none last), crowding only as the tie-break of equal scores, id
    std::vector<RankedCandidate> sorted = rc;
    std::sort(sorted.begin(), sorted.end(), [](const RankedCandidate& a, const RankedCandidate& b) {
        if (a.front != b.front) return a.front < b.front;
        if (a.preferenceScore.has_value() != b.preferenceScore.has_value()) return a.preferenceScore.has_value();
        if (a.preferenceScore && *a.preferenceScore != *b.preferenceScore) return *a.preferenceScore > *b.preferenceScore;
        if (a.crowding != b.crowding) return a.crowding > b.crowding;
        return a.id < b.id;
    });
    for (std::size_t i = 0; i < sorted.size(); ++i) sorted[i].rank = i;
    // diversity archive
    for (const auto& c : sorted) {
        if (r.archive.size() >= o.archiveSize) break;
        if (c.unknownObjectives.size() == m) continue;
        bool far = true;
        for (auto a : r.archive) {
            const auto& other = rc[a].objectiveValues;
            double s = 0.0;
            int common = 0;
            for (std::size_t k = 0; k < m; ++k)
                if (c.objectiveValues[k] && other[k]) { const double d = *c.objectiveValues[k] - *other[k]; s += d * d; ++common; }
            const double dist = common ? std::sqrt(s / common) : 1.0;
            if (dist < o.archiveMinDistance) { far = false; break; }
        }
        if (far) r.archive.push_back(c.index);
    }
    r.ranked = std::move(sorted);
    return r;
}

std::vector<Objective> objectivesFromCalibration(const CalibrationProfile& p, const std::string& style, const std::vector<std::string>& metricIds) {
    std::vector<Objective> out;
    for (const auto& id : metricIds) {
        const TargetDistribution* t = findTarget(p, style, id);
        if (!t || !t->sufficient) continue;
        out.push_back({id, ObjectiveSense::Target, 1.0, t->low, t->high});
    }
    return out;
}

std::vector<Objective> syntheticRankingObjectives() {
    return {{"pitch.range_semitones", ObjectiveSense::More}, {"rhythm.syncopation", ObjectiveSense::More}, {"texture.polyphony_mean", ObjectiveSense::More}};
}

std::vector<RankCandidate> syntheticRankingCandidates(std::size_t n, std::uint64_t seed) {
    std::uint64_t x = seed;
    auto next = [&x]() {
        x = x * 6364136223846793005ULL + 1442695040888963407ULL;
        return static_cast<std::uint32_t>(x >> 33);
    };
    std::vector<RankCandidate> out;
    const auto objectives = syntheticRankingObjectives();
    for (std::size_t i = 0; i < n; ++i) {
        RankCandidate c;
        c.id = "s" + std::to_string(1000 + i);
        for (const auto& obj : objectives) {
            MetricValue v;
            v.id = obj.metricId;
            v.unknown = next() % 10 == 0;
            v.value = v.unknown ? 0.0 : static_cast<double>(next() % 11) / 10.0;
            v.raw = v.value;
            v.confidence = v.unknown ? 0.0 : 1.0;
            v.explanation = "synthetic oracle value (MG-274), not a metric computation";
            c.metrics.push_back(v);
        }
        out.push_back(std::move(c));
    }
    return out;
}

std::string rankingJson(const RankingResult& r, const RankingOptions& o) {
    auto num = [](const std::optional<double>& v) { return v ? Json(*v) : Json(); };
    Json root = Json::object();
    root[std::string("schema")] = kRankingSchemaVersion;
    root[std::string("policy")] = unknownPolicyName(r.policy);
    root[std::string("order")] = kRankingOrder;
    root[std::string("note")] = r.note;
    JsonArray objs;
    for (const auto& ob : o.objectives) {
        Json j = Json::object();
        j[std::string("metric")] = ob.metricId;
        j[std::string("sense")] = senseName(ob.sense);
        j[std::string("weight")] = ob.weight;
        if (ob.sense == ObjectiveSense::Target) { j[std::string("low")] = ob.low; j[std::string("high")] = ob.high; }
        objs.push_back(j);
    }
    root[std::string("objectives")] = Json(std::move(objs));
    JsonArray ranked;
    for (const auto& c : r.ranked) {
        Json j = Json::object();
        j[std::string("id")] = c.id;
        j[std::string("index")] = static_cast<std::int64_t>(c.index);
        j[std::string("rank")] = static_cast<std::int64_t>(c.rank);
        j[std::string("front")] = c.front;
        JsonArray vals;
        for (const auto& v : c.objectiveValues) vals.push_back(num(v));
        j[std::string("values")] = Json(std::move(vals));
        JsonArray unk;
        for (const auto& u : c.unknownObjectives) unk.push_back(Json(u));
        j[std::string("unknown")] = Json(std::move(unk));
        j[std::string("crowding")] = std::isinf(c.crowding) ? Json("inf") : Json(c.crowding);
        j[std::string("preference_score")] = num(c.preferenceScore);
        j[std::string("known_weight_share")] = c.knownWeightShare;
        j[std::string("dominated_by")] = static_cast<std::int64_t>(c.dominatedBy);
        ranked.push_back(j);
    }
    root[std::string("ranked")] = Json(std::move(ranked));
    JsonArray fronts;
    for (const auto& f : r.fronts) {
        JsonArray a;
        for (auto i : f) a.push_back(Json(static_cast<std::int64_t>(i)));
        fronts.push_back(Json(std::move(a)));
    }
    root[std::string("fronts")] = Json(std::move(fronts));
    JsonArray arch;
    for (auto i : r.archive) arch.push_back(Json(static_cast<std::int64_t>(i)));
    root[std::string("archive")] = Json(std::move(arch));
    return root.dump(1) + "\n";
}

}  // namespace mg::analysis
