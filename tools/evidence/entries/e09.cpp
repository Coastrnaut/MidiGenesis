// E09 seed variance of metrics and composite (MG-780, R6-050; migrated by MG-946, Round 7 M6): the analysis of
// scripts/experiments/e09/analysis.py up to the R7 rewrite, ported literally over recorded studio results.
//
// The step list copies the BRIEFS plans into <run>/pool, then per seed makes one `studio lab rank --pool <run>/pool
// --ranker composite --compile-seed S` call and per brief one `studio metrics --input SONG --seeds S` call, and lists
// the call numbers in steps.json `seeds` [{seed, rank_call, metrics: {brief: call}}]. This file reads those replies:
// composite cells, metric values, per-metric rows (per-metric.json), the seed-insensitive briefs, coverage, the
// composite ICC(1) with a brief-cluster bootstrap (stats.icc1 defaults), the related-pair sensitivity and the outcome.
// Every constant below is the one source (B1).
#include "entry.h"
#include "m6common.h"
#include "pyjson.h"

#include "midigenesis/analysis/experiment_stats.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

namespace mgevidence::entries {

namespace {

namespace xs = mg::xstats;
using mg::Json;
using m6::Call;

Json briefsDefault() {
    Json a = Json::array();
    for (int n = 1; n <= 24; ++n) {
        char b[16];
        std::snprintf(b, sizeof b, "main-%02d", n);
        a.push(Json(b));
    }
    return a;
}

Json seedsDefault() {
    Json a = Json::array();
    for (int k = 0; k < 20; ++k) a.push(Json(static_cast<std::int64_t>(20261203 + k)));
    return a;
}

// One brief's values in seed insertion order: (seed, value) with the value as the reply printed it.
using SeedMap = std::vector<std::pair<std::int64_t, Json>>;

const Json* findSeed(const SeedMap& m, std::int64_t s) {
    for (const auto& kv : m)
        if (kv.first == s) return &kv.second;
    return nullptr;
}

void setSeed(SeedMap& m, std::int64_t s, const Json& v) {
    for (auto& kv : m)
        if (kv.first == s) {
            kv.second = v;
            return;
        }
    m.emplace_back(s, v);
}

// `icc_row`: (estimate or null, the stats.icc1 row).
std::pair<Json, Json> iccRow(const std::vector<std::vector<double>>& groups, int resamples = xs::kBootstrapResamples) {
    Json row = xs::icc1(groups, resamples, xs::kBootstrapSeed);
    return {m6::num(row["estimate"]), row};
}

// Python sum() over the floats of a generator (3.12: compensated).
double pysum(const std::vector<double>& v) { return xs::pySum(v); }

Json perMetric(const std::vector<std::pair<std::string, SeedMap>>& values) {
    std::set<std::string> ids;
    for (const auto& [b, seeds] : values)
        for (const auto& [s, vals] : seeds)
            if (vals.isObject())
                for (const auto& [k, v] : vals.asObject()) ids.insert(k);
    Json rows = Json::array();
    for (const auto& mid : ids) {
        std::vector<std::vector<double>> groups;
        std::int64_t known = 0;
        for (const auto& [b, seeds] : values) {
            std::vector<double> g;
            for (const auto& [s, vals] : seeds) {
                const Json v = m6::num(vals[mid]);
                if (!v.isNull()) g.push_back(v.asDouble());
            }
            known += static_cast<std::int64_t>(g.size());
            groups.push_back(g);
        }
        std::vector<std::vector<double>> used;
        for (auto& g : groups)
            if (g.size() >= 2) used.push_back(g);
        Json row = Json::object();
        row["id"] = Json(mid);
        row["known"] = Json(known);
        row["briefs_used"] = Json(static_cast<std::int64_t>(used.size()));
        row["icc"] = Json();
        row["seed_sd"] = Json();
        if (used.size() < 2) {
            row["reason"] = Json("fewer than 2 briefs with at least 2 known values");
        } else {
            std::int64_t n = 0;
            for (const auto& g : used) n += static_cast<std::int64_t>(g.size());
            const auto k = static_cast<std::int64_t>(used.size());
            std::vector<double> sq;
            for (const auto& g : used) {
                const double mean = pysum(g) / static_cast<double>(g.size());
                for (double x : g) sq.push_back((x - mean) * (x - mean));
            }
            const double msw = pysum(sq) / static_cast<double>(n - k);
            row["seed_sd"] = Json(pyRound(std::sqrt(msw), 9));
            const auto [est, r] = iccRow(used, 1);
            if (est.isNull()) row["reason"] = Json("no variance (all known values equal)");
            else row["icc"] = Json(pyRound(est.asDouble(), 9));
        }
        rows.push(row);
    }
    return rows;
}

std::vector<double> asDoubles(const std::vector<Json>& v) {
    std::vector<double> out;
    for (const auto& x : v) out.push_back(x.asDouble());
    return out;
}

EntryOutput analyze(const EntryInput& in) {
    EntryOutput out;
    m6::Reader rd{in, out};
    const auto briefs = m6::strList(in.c("BRIEFS"));
    const auto seeds = m6::intList(in.c("SEEDS"));
    const double threshold = in.c("THRESHOLD").asDouble();
    const auto drop = m6::strList(in.c("RELATED_DROP"));

    const Call catalog = rd.callOrRefuse(in.steps["catalog_call"], "studio --help");
    const auto ids = m6::catalogIds(catalog);
    std::vector<std::string> missing;
    for (const char* c : {"lab rank", "metrics"})
        if (!ids.count(c)) missing.push_back(c);
    if (!missing.empty()) {
        std::string joined;
        for (const auto& m : missing) joined += (joined.empty() ? "" : ", ") + m;
        std::string first = missing[0];
        std::replace(first.begin(), first.end(), ' ', '_');
        Json cov = Json::object();
        cov["unit"] = Json("24 briefs x 20 seeds");
        cov["status"] = Json("no_" + first);
        Json covs = Json::array();
        covs.push(cov);
        out.result["outcome"] = Json("not_estimable");
        out.result["reason"] = Json("no studio " + joined + " in this build");
        out.result["coverage"] = covs;
        return out;
    }

    std::map<std::string, SeedMap> composite, values;
    for (const auto& b : briefs) composite[b], values[b];
    Json objectives;
    Json coverage = Json::array();
    const Json& plan = needArray(in.steps, "seeds", "", "steps.json");
    if (plan.size() != seeds.size())
        throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json seeds do not match SEEDS");
    for (std::size_t si = 0; si < seeds.size(); ++si) {
        const Json& cell = plan.asArray()[si];
        const std::int64_t seed = seeds[si];
        if (!cell["seed"].isInt() || cell["seed"].asInt() != seed)
            throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json seed order differs from SEEDS");
        // composite_row
        std::string failed;
        std::map<std::string, Json> scores;
        const Call rank = rd.call(cell["rank_call"]);
        const std::string unit = "lab rank|" + std::to_string(seed);
        if (!rank.refused.empty()) {
            rd.exclude(unit, "recorded input " + rank.refused);
            failed = "excluded:recorded_input";
        } else if (rank.timeout() || !rank.env || rank.code() != 0) {
            rd.exclude(unit, rank.failReason());
            failed = rank.timeout() ? "excluded:timeout" : "excluded:exit " + std::to_string(rank.code());
        } else {
            const Json& res = needObject(*rank.env, "result", "", rank.path);
            const Json& ranking = needObject(res, "ranking", "result", rank.path);
            for (const auto& o : needArray(ranking, "order", "result.ranking", rank.path).asArray()) {
                const Json& idv = need(o, "id", "result.ranking.order[]", rank.path);
                std::string id = idv.isString() ? idv.asString() : idv.dump();
                if (id.size() >= 4 && id.compare(id.size() - 4, 4, ".mgl") == 0) id.resize(id.size() - 4);
                scores[id] = m6::num(need(o, "score", "result.ranking.order[]", rank.path));
            }
            const Json& obj = need(res, "objectives", "result", rank.path);
            if (!m6::truthy(objectives)) objectives = obj;
        }
        for (const auto& b : briefs) {
            std::string status = failed;
            if (failed.empty()) {
                const auto it = scores.find(b);
                status = it != scores.end() && !it->second.isNull() ? "observed" : "no_score";
            }
            if (status == "observed") setSeed(composite[b], seed, scores[b]);
            const Call mc = rd.call(cell["metrics"][b]);
            const std::string munit = "metrics|" + b + "|" + std::to_string(seed);
            if (!mc.refused.empty()) {
                rd.exclude(munit, "recorded input " + mc.refused);
            } else if (mc.timeout() || !mc.env || mc.code() != 0) {
                rd.exclude(munit, mc.failReason());
            } else {
                const Json& res = needObject(*mc.env, "result", "", mc.path);
                const Json& v = need(res, "values", "result", mc.path);
                setSeed(values[b], seed, m6::truthy(v) ? v : Json::object());
            }
            Json row = Json::object();
            row["brief"] = Json(b);
            row["seed"] = Json(seed);
            row["status"] = Json(status);
            coverage.push(row);
        }
    }
    std::vector<std::pair<std::string, SeedMap>> nonEmpty;
    for (const auto& b : briefs)
        if (!values[b].empty()) nonEmpty.emplace_back(b, values[b]);
    const Json rows = perMetric(nonEmpty);
    std::int64_t defined = 0, ge = 0, below = 0;
    for (const auto& r : rows.asArray()) {
        if (!r["icc"].isNull()) {
            ++defined;
            if (r["icc"].asDouble() >= threshold) ++ge;
        }
        if (r["known"].asInt() < static_cast<std::int64_t>(briefs.size() * seeds.size())) ++below;
    }
    Json pm = Json::object();
    Json seedsJson = Json::array();
    for (auto s : seeds) seedsJson.push(Json(s));
    pm["seeds"] = seedsJson;
    pm["briefs"] = m6::strArray(briefs);
    pm["interpretation"] = Json("diagnostic, not quality; point estimates");
    pm["metrics"] = rows;
    writeRunJson(in, out, "per-metric.json", pm);

    std::vector<std::string> insensitive;
    for (const auto& b : briefs) {
        const auto& m = composite[b];
        bool same = !m.empty();
        for (const auto& kv : m) same = same && kv.second.asDouble() == m.front().second.asDouble();
        if (same && m.size() == seeds.size()) insensitive.push_back(b);
    }
    Json secondary = Json::object();
    secondary["objectives"] = objectives;
    secondary["metrics_reported"] = Json(static_cast<std::int64_t>(rows.size()));
    secondary["metrics_icc_defined"] = Json(defined);
    secondary["metrics_icc_ge_0_5"] = Json(ge);
    secondary["metrics_known_below_480"] = Json(below);
    Json ins = Json::object();
    ins["count"] = Json(static_cast<std::int64_t>(insensitive.size()));
    ins["briefs"] = m6::strArray(insensitive);
    secondary["seed_insensitive_briefs"] = ins;

    std::int64_t unobserved = 0;
    for (const auto& c : coverage.asArray())
        if (c["status"].asString() != "observed") ++unobserved;
    if (unobserved) {
        out.result["outcome"] = Json("not_estimable");
        out.result["reason"] = Json(std::to_string(unobserved) + " of " + std::to_string(coverage.size()) +
                                    " composite cells not observed");
        out.result["coverage"] = coverage;
        out.result["secondary"] = secondary;
        return out;
    }
    auto matrix = [&](const std::vector<std::string>& bs) {
        std::vector<std::vector<double>> g;
        for (const auto& b : bs) {
            std::vector<Json> row;
            for (auto s : seeds) row.push_back(*findSeed(composite[b], s));
            g.push_back(asDoubles(row));
        }
        return g;
    };
    const auto [est, row] = iccRow(matrix(briefs));
    if (est.isNull()) {
        const Json& reason = row["reason"];
        out.result["outcome"] = Json("not_estimable");
        out.result["reason"] = Json("composite ICC undefined: " +
                                    (m6::truthy(reason) ? reason.asString() : std::string("no variance")));
        out.result["coverage"] = coverage;
        out.result["secondary"] = secondary;
        return out;
    }
    std::vector<std::string> kept;
    for (const auto& b : briefs)
        if (std::find(drop.begin(), drop.end(), b) == drop.end()) kept.push_back(b);
    const auto [sEst, sRow] = iccRow(matrix(kept));
    Json sens = Json::object();
    sens["label"] = Json("sensitivity: composite ICC without main-03 and main-15 (related by construction to main-02 and "
                         "main-13)");
    sens["estimate"] = sEst;
    sens["interval"] = m6::truthy(sRow["interval"]) ? sRow["interval"] : Json::array();
    sens["n_briefs"] = Json(static_cast<std::int64_t>(kept.size()));
    secondary["related_pair_sensitivity"] = sens;
    const double e = est.asDouble();
    Json primary = Json::object();
    primary["metric"] = Json("ICC(1) of the composite (between-brief share of variance)");
    primary["estimate"] = est;
    primary["interval"] = row["interval"];
    primary["method"] = row["method"];
    primary["n_briefs"] = Json(static_cast<std::int64_t>(briefs.size()));
    primary["n_seeds"] = Json(static_cast<std::int64_t>(seeds.size()));
    primary["seeds"] = seedsJson;
    primary["support_predicate"] = Json("composite_icc >= " + xs::pyRepr(threshold));
    primary["mde"] = Json("not_applicable: check on a frozen set (no test, no p)");
    out.result["outcome"] = Json(e >= threshold ? "support" : "contrary");
    out.result["primary"] = primary;
    out.result["secondary"] = secondary;
    if (e < threshold)
        out.result["reason"] = Json("composite ICC " + m6::fixed(e, 3) + " < " + xs::pyRepr(threshold) +
                                    ": seed noise dominates brief differences");
    if (!insensitive.empty()) {
        Json notes = Json::array();
        notes.push(Json(std::to_string(insensitive.size()) + " of 24 briefs have a seed-insensitive composite; a high ICC "
                        "follows partly from engine construction"));
        out.result["notes"] = notes;
    }
    return out;
}

}  // namespace

EntryDef e09Entry() {
    EntryDef e;
    e.id = "E09";
    e.summary = "seed variance of metrics and composite: ICC(1) of the composite over 24 briefs x 20 seeds (MG-780)";
    Json drop = Json::array();
    drop.push(Json("main-03"));
    drop.push(Json("main-15"));
    e.constants = {
        {"BRIEFS", briefsDefault(), true},
        {"SEEDS", seedsDefault(), true},
        {"SONGS", Json("tests/fixtures/r6/main/songs"), false},
        {"RELATED_DROP", drop, false},
        {"THRESHOLD", Json(0.5), false},
    };
    e.methods = {"icc1"};
    e.analyze = analyze;
    return e;
}

}  // namespace mgevidence::entries
