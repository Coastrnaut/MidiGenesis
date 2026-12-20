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

// MG-647: the one unknown-policy decision point (see ranking.h).
std::optional<double> policyValue(const std::optional<double>& v, UnknownPolicy p) {
    if (v) return v;
    if (p == UnknownPolicy::Pessimistic) return -1.0;
    return std::nullopt;
}

std::string unknownPolicyRule(UnknownPolicy p) {
    return p == UnknownPolicy::Pessimistic
               ? "pessimistic: an unknown value ranks below every known value (-1 on the 0..1 scale) in every ranker; legacy opt-in, never the default"
               : "exclude: an unknown value is left out of its objective and counted, never imputed as 0; every ranker applies the same rule";
}

Result<UnknownPolicy> unknownPolicyFromName(const std::string& name) {
    if (name == "incomparable" || name == "exclude") return UnknownPolicy::Incomparable;
    if (name == "pessimistic") return UnknownPolicy::Pessimistic;
    return Result<UnknownPolicy>::fail("ranking.bad_options", "unknown policy '" + name + "' (expected incomparable, exclude or pessimistic)");
}

KendallTau kendallTauB(const std::vector<std::optional<double>>& x, const std::vector<std::optional<double>>& y) {
    KendallTau t;
    std::vector<std::pair<double, double>> v;
    for (std::size_t i = 0; i < x.size() && i < y.size(); ++i)
        if (x[i] && y[i]) v.emplace_back(*x[i], *y[i]);
    t.n = v.size();
    if (t.n < 2) { t.reason = "too_few"; return t; }
    long long conc = 0, disc = 0, tiesX = 0, tiesY = 0;
    for (std::size_t i = 0; i < v.size(); ++i)
        for (std::size_t j = i + 1; j < v.size(); ++j) {
            const double dx = v[j].first - v[i].first, dy = v[j].second - v[i].second;
            if (dx == 0.0) ++tiesX;
            if (dy == 0.0) ++tiesY;
            if (dx == 0.0 || dy == 0.0) continue;
            ((dx > 0.0) == (dy > 0.0) ? conc : disc) += 1;
        }
    const long long n0 = static_cast<long long>(t.n) * static_cast<long long>(t.n - 1) / 2;
    if (tiesX == n0 || tiesY == n0) { t.reason = "constant"; return t; }
    t.tau = static_cast<double>(conc - disc) / std::sqrt(static_cast<double>(n0 - tiesX) * static_cast<double>(n0 - tiesY));
    return t;
}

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
        const auto ra = policyValue(a[i], p), rb = policyValue(b[i], p);  // MG-647: the one unknown policy
        if (!ra || !rb) return false;                                       // unresolved on either side: incomparable
        const double x = *ra, y = *rb;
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
        double ws = 0.0, known = 0.0, resolvedWeight = 0.0;
        for (const auto& obj : o.objectives) {
            const MetricValue* mv = nullptr;
            for (const auto& v : candidates[i].metrics) if (v.id == obj.metricId) { mv = &v; break; }
            auto val = objectiveValue(obj, mv);
            x.objectiveValues.push_back(val);
            if (!val) x.unknownObjectives.push_back(obj.metricId);
            else if (obj.weight > 0.0) known += obj.weight;
            const auto rv = policyValue(val, o.unknownPolicy);  // MG-647: composite score uses the one unknown policy
            if (rv && obj.weight > 0.0) { ws += obj.weight * *rv; resolvedWeight += obj.weight; }
        }
        if (resolvedWeight > 0.0) x.preferenceScore = ws / resolvedWeight;
        x.knownWeightShare = weightSum > 0.0 ? known / weightSum : 0.0;
    }
    // MG-647 conflict diagnostic, before the Pareto sort: missingness (raw unknowns) and pairwise Kendall tau-b over
    // policy-resolved values.
    {
        auto& d = r.diagnostic;
        d.candidates = n;
        d.policy = o.unknownPolicy;
        std::size_t allUnknown = 0;
        std::vector<std::vector<std::optional<double>>> cols(m, std::vector<std::optional<double>>(n));
        for (std::size_t k = 0; k < m; ++k) {
            ObjectiveMissingness mm;
            mm.metricId = o.objectives[k].metricId;
            for (std::size_t i = 0; i < n; ++i) {
                if (rc[i].objectiveValues[k]) ++mm.known;
                else ++mm.unknown;
                cols[k][i] = policyValue(rc[i].objectiveValues[k], o.unknownPolicy);
            }
            mm.rate = n ? static_cast<double>(mm.unknown) / static_cast<double>(n) : 0.0;
            allUnknown += mm.unknown;
            d.missingness.push_back(std::move(mm));
        }
        d.missingRate = n * m != 0 ? static_cast<double>(allUnknown) / static_cast<double>(n * m) : 0.0;
        for (std::size_t a = 0; a < m; ++a)
            for (std::size_t b = a + 1; b < m; ++b) {
                ObjectivePairConflict pc;
                pc.a = a;
                pc.b = b;
                pc.metricA = o.objectives[a].metricId;
                pc.metricB = o.objectives[b].metricId;
                const auto t = kendallTauB(cols[a], cols[b]);
                pc.n = t.n;
                pc.tau = t.tau;
                pc.reason = t.reason;
                pc.conflicting = t.tau && *t.tau < 0.0;
                d.pairs.push_back(std::move(pc));
            }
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
    r.diagnostic.frontSize = r.fronts.empty() ? 0 : r.fronts.front().size();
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
    // diversity archive (MG-1231: every ranked candidate gets an archive decision; the keep rule is unchanged)
    for (const auto& c : sorted) {
        ArchiveDecision ad;
        ad.index = c.index;
        ad.id = c.id;
        if (r.archive.size() >= o.archiveSize) {
            ad.decision = "archive_full";
            r.archiveDecisions.push_back(std::move(ad));
            continue;
        }
        if (c.unknownObjectives.size() == m) {
            ad.decision = "all_unknown";
            r.archiveDecisions.push_back(std::move(ad));
            continue;
        }
        bool far = true;
        for (auto a : r.archive) {
            const auto& other = rc[a].objectiveValues;
            double s = 0.0;
            int common = 0;
            for (std::size_t k = 0; k < m; ++k)
                if (c.objectiveValues[k] && other[k]) { const double d = *c.objectiveValues[k] - *other[k]; s += d * d; ++common; }
            const double dist = common ? std::sqrt(s / common) : 1.0;
            if (dist < o.archiveMinDistance) {
                far = false;
                ad.mergedInto = a;
                ad.distance = dist;
                break;
            }
        }
        if (far) r.archive.push_back(c.index);
        ad.decision = far ? "kept" : "merged";
        r.archiveDecisions.push_back(std::move(ad));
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

namespace {
Json diagnosticJson(const ConflictDiagnostic& d) {
    Json j = Json::object();
    j[std::string("candidates")] = static_cast<std::int64_t>(d.candidates);
    j[std::string("front_size")] = static_cast<std::int64_t>(d.frontSize);
    j[std::string("policy")] = unknownPolicyName(d.policy);
    j[std::string("missing_rate")] = d.missingRate;
    JsonArray pairs;
    for (const auto& p : d.pairs) {
        Json x = Json::object();
        x[std::string("a")] = static_cast<std::int64_t>(p.a);
        x[std::string("b")] = static_cast<std::int64_t>(p.b);
        x[std::string("metric_a")] = p.metricA;
        x[std::string("metric_b")] = p.metricB;
        x[std::string("n")] = static_cast<std::int64_t>(p.n);
        x[std::string("tau")] = p.tau ? Json(*p.tau) : Json();
        x[std::string("conflicting")] = p.conflicting;
        x[std::string("reason")] = p.reason;
        pairs.push_back(x);
    }
    j[std::string("pairs")] = Json(std::move(pairs));
    JsonArray miss;
    for (const auto& mm : d.missingness) {
        Json x = Json::object();
        x[std::string("metric")] = mm.metricId;
        x[std::string("known")] = static_cast<std::int64_t>(mm.known);
        x[std::string("unknown")] = static_cast<std::int64_t>(mm.unknown);
        x[std::string("rate")] = mm.rate;
        miss.push_back(x);
    }
    j[std::string("missingness")] = Json(std::move(miss));
    return j;
}
Json objectivesJson(const RankingOptions& o) {
    JsonArray objs;
    for (const auto& ob : o.objectives) {
        Json j = Json::object();
        j[std::string("metric")] = ob.metricId;
        j[std::string("sense")] = senseName(ob.sense);
        j[std::string("weight")] = ob.weight;
        if (ob.sense == ObjectiveSense::Target) { j[std::string("low")] = ob.low; j[std::string("high")] = ob.high; }
        objs.push_back(j);
    }
    return Json(std::move(objs));
}
}  // namespace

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
    root[std::string("diagnostic")] = diagnosticJson(r.diagnostic);  // MG-647 (additive)
    return root.dump(1) + "\n";
}

// ---------------- MG-647 selectable rankers ----------------

std::string rankerName(RankerKind k) {
    switch (k) {
        case RankerKind::Pareto: return "pareto";
        case RankerKind::Composite: return "composite";
        case RankerKind::Chebyshev: return "chebyshev";
        case RankerKind::Sweep: return "sweep";
    }
    return "pareto";
}

Result<RankerKind> rankerFromName(const std::string& name) {
    for (auto k : {RankerKind::Pareto, RankerKind::Composite, RankerKind::Chebyshev, RankerKind::Sweep})
        if (rankerName(k) == name) return k;
    return Result<RankerKind>::fail("ranking.bad_options", "unknown ranker '" + name + "' (expected pareto, composite, chebyshev or sweep)");
}

std::optional<double> chebyshevScore(const std::vector<std::optional<double>>& resolved, const std::vector<double>& weights) {
    double sum = 0.0;
    for (std::size_t k = 0; k < weights.size() && k < resolved.size(); ++k)
        if (weights[k] > 0.0) sum += weights[k];
    if (!(sum > 0.0)) return std::nullopt;
    std::optional<double> s;
    for (std::size_t k = 0; k < weights.size() && k < resolved.size(); ++k) {
        if (!(weights[k] > 0.0) || !resolved[k]) continue;
        const double t = weights[k] / sum * (1.0 - *resolved[k]);
        if (!s || t > *s) s = t;
    }
    return s;
}

namespace {
std::size_t gridCount(std::size_t m, std::size_t steps) {  // C(steps + m - 1, m - 1), saturating above the cap
    if (m == 0 || steps == 0) return 0;
    long double r = 1.0L;
    for (std::size_t i = 1; i < m; ++i) {
        r = r * static_cast<long double>(steps + i) / static_cast<long double>(i);
        if (r > 1e12L) return std::numeric_limits<std::size_t>::max();
    }
    return static_cast<std::size_t>(r + 0.5L);
}
void gridRec(std::size_t m, std::size_t left, std::size_t steps, std::vector<std::size_t>& cur, std::vector<std::vector<double>>& out) {
    if (cur.size() + 1 == m) {
        cur.push_back(left);
        std::vector<double> w;
        for (auto c : cur) w.push_back(static_cast<double>(c) / static_cast<double>(steps));
        out.push_back(std::move(w));
        cur.pop_back();
        return;
    }
    for (std::size_t c = left + 1; c-- > 0;) {
        cur.push_back(c);
        gridRec(m, left - c, steps, cur, out);
        cur.pop_back();
    }
}
// Chebyshev order of `idx` by `weights`: score asc, none last, more resolved objectives first, id asc.
// MG-1230: inside a group of exactly equal scores a candidate never follows one it weakly dominates (policy-resolved
// values, the MG-274 relation): the group is emitted by repeatedly taking the first remaining member, in the order
// above, that no remaining member dominates. A group without a dominance pair keeps the order above unchanged.
std::vector<std::size_t> chebyshevOrder(const std::vector<SelectedCandidate>& c, const std::vector<std::optional<double>>& scores,
                                        UnknownPolicy policy) {
    std::vector<std::size_t> idx(c.size());
    for (std::size_t i = 0; i < idx.size(); ++i) idx[i] = i;
    std::sort(idx.begin(), idx.end(), [&](std::size_t a, std::size_t b) {
        if (scores[a].has_value() != scores[b].has_value()) return scores[a].has_value();
        if (scores[a] && *scores[a] != *scores[b]) return *scores[a] < *scores[b];
        if (c[a].resolvedObjectives != c[b].resolvedObjectives) return c[a].resolvedObjectives > c[b].resolvedObjectives;
        return c[a].id < c[b].id;
    });
    for (std::size_t from = 0; from < idx.size();) {
        std::size_t to = from + 1;
        if (scores[idx[from]])
            while (to < idx.size() && scores[idx[to]] && *scores[idx[to]] == *scores[idx[from]]) ++to;
        if (to - from > 1) {
            std::vector<std::size_t> rest(idx.begin() + static_cast<std::ptrdiff_t>(from), idx.begin() + static_cast<std::ptrdiff_t>(to));
            for (std::size_t out = from; out < to; ++out) {
                std::size_t pick = 0;
                for (std::size_t k = 0; k < rest.size(); ++k) {
                    bool dominated = false;
                    for (std::size_t j = 0; j < rest.size() && !dominated; ++j)
                        dominated = j != k && objectiveDominates(c[rest[j]].values, c[rest[k]].values, policy);
                    if (!dominated) {
                        pick = k;
                        break;
                    }
                }
                idx[out] = rest[pick];
                rest.erase(rest.begin() + static_cast<std::ptrdiff_t>(pick));
            }
        }
        from = to;
    }
    return idx;
}
}  // namespace

std::vector<std::vector<double>> simplexWeightGrid(std::size_t m, std::size_t steps) {
    std::vector<std::vector<double>> out;
    if (m == 0 || steps == 0) return out;
    std::vector<std::size_t> cur;
    gridRec(m, steps, steps, cur, out);
    return out;
}

Result<SelectionReport> selectCandidates(const std::vector<RankCandidate>& candidates, const SelectionOptions& o) {
    auto base = rankCandidates(candidates, o.ranking);
    if (!base.ok()) return base.error();
    const std::size_t m = o.ranking.objectives.size();
    std::vector<double> weights;
    for (const auto& ob : o.ranking.objectives) weights.push_back(ob.weight);
    if (o.ranker == RankerKind::Chebyshev && std::none_of(weights.begin(), weights.end(), [](double w) { return w > 0.0; }))
        return Result<SelectionReport>::fail("ranking.bad_options", "chebyshev needs at least one objective weight > 0");
    std::size_t vectors = 0;
    if (o.ranker == RankerKind::Sweep) {
        if (o.sweepSteps == 0) return Result<SelectionReport>::fail("ranking.bad_options", "sweep steps must be >= 1");
        vectors = gridCount(m, o.sweepSteps);
        if (vectors > kMaxSweepVectors)
            return Result<SelectionReport>::fail("ranking.bad_options", "sweep grid has more than " + std::to_string(kMaxSweepVectors) + " weight vectors");
    }
    SelectionReport rep;
    rep.ranker = o.ranker;
    rep.policy = o.ranking.unknownPolicy;
    rep.pareto = std::move(base).take();
    rep.diagnostic = rep.pareto.diagnostic;
    rep.sweepVectors = vectors;
    // candidates in rankCandidates order, with policy-resolved values (identical for every ranker)
    std::vector<SelectedCandidate> c;
    for (const auto& x : rep.pareto.ranked) {
        SelectedCandidate s;
        s.index = x.index;
        s.id = x.id;
        s.front = x.front;
        s.unknownObjectives = x.unknownObjectives;
        for (const auto& v : x.objectiveValues) {
            s.values.push_back(policyValue(v, o.ranking.unknownPolicy));
            if (s.values.back()) ++s.resolvedObjectives;
        }
        s.score = x.preferenceScore;
        c.push_back(std::move(s));
    }
    std::vector<std::size_t> order(c.size());
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
    switch (o.ranker) {
        case RankerKind::Pareto: break;  // the rankCandidates order, unchanged
        case RankerKind::Composite:
            std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
                if (c[a].score.has_value() != c[b].score.has_value()) return c[a].score.has_value();
                if (c[a].score && *c[a].score != *c[b].score) return *c[a].score > *c[b].score;
                return c[a].id < c[b].id;
            });
            break;
        case RankerKind::Chebyshev: {
            std::vector<std::optional<double>> sc;
            for (const auto& x : c) sc.push_back(chebyshevScore(x.values, weights));
            for (std::size_t i = 0; i < c.size(); ++i) c[i].score = sc[i];
            order = chebyshevOrder(c, sc, o.ranking.unknownPolicy);
            break;
        }
        case RankerKind::Sweep: {
            const auto grid = simplexWeightGrid(m, o.sweepSteps);
            std::vector<double> rankSum(c.size(), 0.0);
            std::vector<bool> everScored(c.size(), false);
            for (const auto& w : grid) {
                std::vector<std::optional<double>> sc;
                for (std::size_t i = 0; i < c.size(); ++i) {
                    sc.push_back(chebyshevScore(c[i].values, w));
                    if (sc.back()) everScored[i] = true;
                }
                const auto ord = chebyshevOrder(c, sc, o.ranking.unknownPolicy);
                for (std::size_t pos = 0; pos < ord.size(); ++pos) rankSum[ord[pos]] += static_cast<double>(pos);
                if (!ord.empty() && sc[ord[0]]) ++c[ord[0]].sweepWins;
            }
            for (std::size_t i = 0; i < c.size(); ++i) {
                c[i].sweepMeanRank = grid.empty() ? 0.0 : rankSum[i] / static_cast<double>(grid.size());
                c[i].score = everScored[i] ? std::optional<double>(c[i].sweepMeanRank) : std::nullopt;
            }
            std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
                if (c[a].score.has_value() != c[b].score.has_value()) return c[a].score.has_value();
                if (c[a].sweepWins != c[b].sweepWins) return c[a].sweepWins > c[b].sweepWins;
                if (c[a].sweepMeanRank != c[b].sweepMeanRank) return c[a].sweepMeanRank < c[b].sweepMeanRank;
                return c[a].id < c[b].id;
            });
            break;
        }
    }
    for (std::size_t pos = 0; pos < order.size(); ++pos) {
        rep.order.push_back(c[order[pos]]);
        rep.order.back().rank = pos;
    }
    return rep;
}

std::string selectionJson(const SelectionReport& r, const SelectionOptions& o) {
    auto num = [](const std::optional<double>& v) { return v ? Json(*v) : Json(); };
    Json root = Json::object();
    root[std::string("schema")] = kSelectionSchemaVersion;
    root[std::string("ranker")] = rankerName(r.ranker);
    root[std::string("policy")] = unknownPolicyName(r.policy);
    root[std::string("rule")] = unknownPolicyRule(r.policy);
    root[std::string("objectives")] = objectivesJson(o.ranking);
    root[std::string("diagnostic")] = diagnosticJson(r.diagnostic);
    root[std::string("sweep_vectors")] = static_cast<std::int64_t>(r.sweepVectors);
    JsonArray order;
    for (const auto& c : r.order) {
        Json j = Json::object();
        j[std::string("id")] = c.id;
        j[std::string("index")] = static_cast<std::int64_t>(c.index);
        j[std::string("rank")] = static_cast<std::int64_t>(c.rank);
        j[std::string("front")] = c.front;
        j[std::string("score")] = num(c.score);
        j[std::string("resolved_objectives")] = static_cast<std::int64_t>(c.resolvedObjectives);
        JsonArray vals;
        for (const auto& v : c.values) vals.push_back(num(v));
        j[std::string("values")] = Json(std::move(vals));
        JsonArray unk;
        for (const auto& u : c.unknownObjectives) unk.push_back(Json(u));
        j[std::string("unknown")] = Json(std::move(unk));
        j[std::string("sweep_wins")] = static_cast<std::int64_t>(c.sweepWins);
        j[std::string("sweep_mean_rank")] = c.sweepMeanRank;
        order.push_back(j);
    }
    root[std::string("order")] = Json(std::move(order));
    return root.dump(1) + "\n";
}

std::vector<RankReversal> rankReversals(const std::vector<std::string>& previousOrder, const std::vector<std::string>& currentOrder) {
    std::map<std::string, int> now;
    for (std::size_t i = 0; i < currentOrder.size(); ++i) now.emplace(currentOrder[i], static_cast<int>(i) + 1);
    std::vector<RankReversal> out;
    for (std::size_t i = 0; i < previousOrder.size(); ++i) {
        auto ia = now.find(previousOrder[i]);
        if (ia == now.end()) continue;
        for (std::size_t j = i + 1; j < previousOrder.size(); ++j) {
            auto ib = now.find(previousOrder[j]);
            if (ib == now.end() || ia->second <= ib->second) continue;
            out.push_back({previousOrder[i], previousOrder[j], static_cast<int>(i) + 1, static_cast<int>(j) + 1, ia->second, ib->second});
        }
    }
    return out;
}

}  // namespace mg::analysis
