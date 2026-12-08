// E11 X7b selection comparison and missingness audit (MG-782, R6-052; migrated by MG-946, Round 7 M6): the analysis
// of scripts/experiments/e11/analysis.py up to the R7 rewrite (with chores C28 and C29), ported literally over
// recorded studio results.
//
// `entry step --step pools` gives the 48 frozen pools (id <song>-<block>, song, SEED_BASE + offset + i). The step list
// writes each pool's pool.json (C28 form), makes per pool one `studio adherence` call and the four `studio lab rank`
// calls in RANKERS order and lists them in steps.json `pools` [{id, adherence_call, rank_calls: {ranker: call}}], with
// the research-owned paper figures (or null) in `figures`. This file reads the replies: cell status and missing
// objectives, the C29 rule (a reply without `objectives`, `missing_objectives` or a candidate's `values` is exit 5),
// per pool the census (top picks, missingness, Kendall tau-b per objective pair, conflict, non-dominated top 3 beside
// the random expectation), per ranker the top-pick pass rates, the paper comparison and the outcome. No test, no p.
#include "entry.h"
#include "m6common.h"
#include "pyjson.h"

#include "midigenesis/analysis/experiment_stats.h"

#include <cmath>
#include <map>
#include <set>

namespace mgevidence::entries {

namespace {

namespace xs = mg::xstats;
using mg::Json;
using m6::Call;

const char* const kRankers[] = {"pareto", "composite", "chebyshev", "sweep"};

Json songsDefault() {
    Json a = Json::array();
    for (int n = 1; n <= 24; ++n) {
        char b[16];
        std::snprintf(b, sizeof b, "main-%02d", n);
        a.push(Json(b));
    }
    return a;
}

// pools(): the frozen pools in SONGS-then-BLOCKS order.
Json pools(const EntryInput& in) {
    Json out = Json::array();
    const auto songs = m6::strList(in.c("SONGS"));
    const Json& blocks = in.c("BLOCKS");
    const auto size = in.c("POOL_SIZE").asInt();
    const auto base = in.c("SEED_BASE").asInt();
    for (const auto& song : songs)
        for (const auto& b : in.c("BLOCK_ORDER").asArray()) {
            Json p = Json::object();
            p["id"] = Json(song + "-" + b.asString());
            p["song"] = Json(song);
            Json seeds = Json::array();
            for (std::int64_t i = 0; i < size; ++i) seeds.push(Json(base + blocks[b.asString()].asInt() + i));
            p["seeds"] = seeds;
            out.push(p);
        }
    return out;
}

Json stepPools(const EntryInput& in) {
    Json r = Json::object();
    r["pools"] = pools(in);
    return r;
}

const Json& required(const Json& obj, const std::string& name, const std::string& path) {
    return need(obj, name, "result", path);
}

struct Cand {
    std::string id;
    std::map<std::string, Json> objectives;  // missing names read as None
    Json get(const std::string& n) const {
        const auto it = objectives.find(n);
        return it == objectives.end() ? Json() : it->second;
    }
};

Json tau(const std::vector<Json>& xs_, const std::vector<Json>& ys) {
    std::vector<double> a, b;
    for (std::size_t i = 0; i < xs_.size() && i < ys.size(); ++i)
        if (!xs_[i].isNull() && !ys[i].isNull()) {
            a.push_back(xs::pyNumber(xs_[i]));
            b.push_back(xs::pyNumber(ys[i]));
        }
    const double t = xs::kendallTauB(a, b);
    return std::isnan(t) ? Json() : Json(pyRound(t, 6));
}

std::set<std::string> nonDominated(const std::vector<Cand>& cands, const std::vector<std::string>& names,
                                   const std::map<std::string, std::string>& directions) {
    auto vec = [&](const Cand& c) {
        std::vector<double> v;
        for (const auto& n : names) {
            const auto d = directions.find(n);
            v.push_back(xs::pyNumber(c.get(n)) * (d != directions.end() && d->second == "min" ? -1 : 1));
        }
        return v;
    };
    std::vector<const Cand*> full;
    for (const auto& c : cands) {
        bool all = true;
        for (const auto& n : names) all = all && !c.get(n).isNull();
        if (all) full.push_back(&c);
    }
    std::set<std::string> out;
    for (const Cand* c : full) {
        const auto v = vec(*c);
        bool dominated = false;
        for (const Cand* o : full) {
            if (o == c) continue;
            const auto w = vec(*o);
            bool ge = true;
            for (std::size_t i = 0; i < v.size(); ++i) ge = ge && w[i] >= v[i];
            if (ge && w != v) {
                dominated = true;
                break;
            }
        }
        if (!dominated) out.insert(c->id);
    }
    return out;
}

std::string candId(const Json& c) {
    if (c.contains("candidate")) return m6::pyStr(c["candidate"]);
    if (c.contains("seed")) return m6::pyStr(c["seed"]);
    return m6::pyStr(c["id"]);
}

struct Cell {
    Json res;
    std::string path;
};

Json censusPool(const std::string& poolId, const std::map<std::string, Cell>& cells, const Json& planPass) {
    Json tops = Json::object();
    std::int64_t missing = 0;
    std::vector<std::string> names;
    std::map<std::string, std::string> directions;
    std::vector<Cand> cands;
    for (const char* ranker : kRankers) {
        const auto it = cells.find(ranker);
        if (it == cells.end()) continue;
        tops[ranker] = planPass;
        if (std::string(ranker) != "composite") continue;
        const Json& res = it->second.res;
        const std::string& path = it->second.path;
        names.clear();
        directions.clear();
        for (const auto& o : required(res, "objectives", path).asArray()) {
            const std::string sense = o["sense"].asString();
            if (sense != "more" && sense != "less" && sense != "target")
                throw EvidenceError(kExitInternal, "entry.analysis_error", "KeyError: '" + sense + "' (" + poolId + "|" +
                                                                               ranker + ": unknown objective sense)");
            names.push_back(o["metric"].asString());
            directions[o["metric"].asString()] = "max";
        }
        cands.clear();
        for (const auto& c : res["ranking"]["order"].asArray()) {
            Cand cd;
            cd.id = candId(c);
            const Json& vals = need(c, "values", "result.ranking.order[]", path);
            for (std::size_t i = 0; i < names.size() && vals.isArray() && i < vals.size(); ++i)
                cd.objectives[names[i]] = vals.asArray()[i];
            cands.push_back(cd);
        }
        missing = 0;
        for (const auto& c : cands)
            for (const auto& n : names)
                if (c.get(n).isNull()) ++missing;
    }
    const auto slots = static_cast<std::int64_t>(cands.size() * names.size());
    Json taus = Json::object();
    for (std::size_t i = 0; i < names.size(); ++i)
        for (std::size_t j = i + 1; j < names.size(); ++j) {
            std::vector<Json> a, b;
            for (const auto& c : cands) {
                a.push_back(c.get(names[i]));
                b.push_back(c.get(names[j]));
            }
            taus[names[i] + "~" + names[j]] = tau(a, b);
        }
    const auto nd = names.empty() ? std::set<std::string>() : nonDominated(cands, names, directions);
    std::vector<Json> passes;
    for (const auto& [k, v] : tops.asObject())
        if (!v.isNull()) {
            bool seen = false;
            for (const auto& p : passes) seen = seen || m6::pyEq(p, v);
            if (!seen) passes.push_back(v);
        }
    bool conflict = false;
    for (const auto& [k, t] : taus.asObject()) conflict = conflict || (!t.isNull() && t.asDouble() < 0);
    std::int64_t top3 = 0;
    for (std::size_t i = 0; i < cands.size() && i < 3; ++i) top3 += nd.count(cands[i].id) ? 1 : 0;
    Json row = Json::object();
    row["pool"] = Json(poolId);
    row["top_pass"] = tops;
    row["discordant"] = Json(passes.size() > 1);
    row["missingness"] = slots ? Json(pyRound(static_cast<double>(missing) / static_cast<double>(slots), 6)) : Json();
    row["kendall"] = taus;
    row["conflict"] = Json(conflict);
    row["composite_top3_nondominated"] = Json(top3);
    row["random_expected"] = cands.empty() ? Json()
                                           : Json(pyRound(3.0 * static_cast<double>(nd.size()) /
                                                              static_cast<double>(cands.size()), 6));
    return row;
}

EntryOutput analyze(const EntryInput& in) {
    EntryOutput out;
    m6::Reader rd{in, out};
    const Json plan = pools(in);
    const Call catalog = rd.callOrRefuse(in.steps["catalog_call"], "studio --help");
    if (!m6::catalogIds(catalog).count("lab rank")) {
        Json cov = Json::array();
        for (const auto& p : plan.asArray())
            for (const char* r : kRankers) {
                Json c = Json::object();
                c["pool"] = p["id"];
                c["ranker"] = Json(r);
                c["status"] = Json("no_rank_command");
                cov.push(c);
            }
        out.result["outcome"] = Json("not_estimable");
        out.result["reason"] = Json("no `studio lab rank` command in this build (MG-720): no ranking");
        out.result["coverage"] = cov;
        return out;
    }
    const Json& recorded = needArray(in.steps, "pools", "", "steps.json");
    if (recorded.size() != plan.size())
        throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json pools do not match the frozen pools");
    Json coverage = Json::array();
    std::vector<Json> rows;
    for (std::size_t pi = 0; pi < plan.size(); ++pi) {
        const Json& pool = plan.asArray()[pi];
        const Json& st = recorded.asArray()[pi];
        const std::string id = pool["id"].asString();
        if (!st["id"].isString() || st["id"].asString() != id)
            throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json pool order differs: " + id);
        // pool_pass
        Json planPass;
        const Call adh = rd.call(st["adherence_call"]);
        if (!adh.refused.empty()) {
            rd.exclude(id + "|adherence", "recorded input " + adh.refused);
        } else if (adh.timeout() || !adh.env) {
            rd.exclude(id + "|adherence", adh.failReason());
        } else {
            const Json* res = nullptr;
            if (adh.code() == 0) res = &needObject(*adh.env, "result", "", adh.path);
            else if ((*adh.env)["result"].isObject()) res = &(*adh.env)["result"];
            const Json outcome = adh.code() == 0 ? need(*res, "outcome", "result", adh.path)
                                                 : (res ? (*res)["outcome"] : Json());
            planPass = Json(outcome.isString() && outcome.asString() == "pass");
        }
        std::map<std::string, Cell> cells;
        for (const char* ranker : kRankers) {
            const Call c = rd.call(st["rank_calls"][ranker]);
            const std::string unit = id + "|" + ranker;
            std::string status;
            Json res;
            if (!c.refused.empty()) {
                rd.exclude(unit, "recorded input " + c.refused);
                status = "excluded:recorded_input";
            } else if (c.timeout() || (!c.env && c.code() != 0)) {
                rd.exclude(unit, c.failReason());
                status = c.timeout() ? "excluded:timeout" : "excluded:exit " + std::to_string(c.code());
            } else {
                Json r = c.env && (*c.env)["result"].isObject() ? (*c.env)["result"] : Json::object();
                if (c.code() == 0 && c.env) {
                    // Condition 10 (contract key table): an exit-0 `lab rank` reply always carries result.ranking and
                    // its order (src/evolution/lab_commands.cpp:472, src/analysis/ranking.cpp:334), so a missing one
                    // fails the analysis (exit 5) instead of the old `missing_output` default.
                    const Json& rr = needObject(*c.env, "result", "", c.path);
                    need(needObject(rr, "ranking", "result", c.path), "order", "result.ranking", c.path);
                }
                const Json& ranking = r["ranking"];
                const Json order = ranking.isObject() ? ranking["order"] : Json();
                if (c.code() != 0 || !order.isArray() || order.size() == 0) {
                    status = "missing_output";
                } else {
                    status = "observed";
                    res = r;
                }
            }
            Json row = Json::object();
            row["pool"] = Json(id);
            row["ranker"] = Json(ranker);
            row["status"] = Json(status);
            row["missing_objectives"] =
                Json(res.isNull() ? std::int64_t{0}
                                  : static_cast<std::int64_t>(required(res, "missing_objectives", c.path).size()));
            coverage.push(row);
            if (!res.isNull()) cells[ranker] = Cell{res, c.path};
        }
        if (cells.size() == 4) rows.push_back(censusPool(id, cells, planPass));
    }
    std::int64_t bad = 0;
    for (const auto& c : coverage.asArray())
        if (c["status"].asString() != "observed") ++bad;
    if (bad) {
        out.result["outcome"] = Json("not_estimable");
        out.result["reason"] = Json("incomplete census: " + std::to_string(bad) + " of " + std::to_string(coverage.size()) +
                                    " pool x ranker cells not observed");
        out.result["coverage"] = coverage;
        return out;
    }
    const auto n = static_cast<std::int64_t>(rows.size());
    Json byRanker = Json::object();
    Json figTop = Json::object();
    for (const char* r : kRankers) {
        std::int64_t top = 0, observed = 0;
        for (const auto& x : rows) {
            const Json& v = x["top_pass"][r];
            if (m6::truthy(v)) ++top;
            if (!v.isNull()) ++observed;
        }
        Json v = Json::object();
        v["top_pass"] = Json(top);
        v["observed"] = Json(observed);
        v["pools"] = Json(n);
        v["rate"] = observed ? Json(pyRound(static_cast<double>(top) / static_cast<double>(observed), 6)) : Json();
        figTop[r] = v["rate"];
        byRanker[r] = v;
    }
    std::int64_t discordant = 0, conflicts = 0, ndObserved = 0;
    std::vector<double> expected;
    Json byPool = Json::array();
    for (const auto& x : rows) {
        discordant += x["discordant"].asBool() ? 1 : 0;
        conflicts += x["conflict"].asBool() ? 1 : 0;
        ndObserved += x["composite_top3_nondominated"].asInt();
        expected.push_back(m6::truthy(x["random_expected"]) ? x["random_expected"].asDouble() : 0.0);
        byPool.push(x);
    }
    Json figures = Json::object();
    figures["discordant_pools"] = Json(discordant);
    figures["top_pass"] = figTop;
    const Json& paper = in.steps["figures"];
    Json diffs = Json::array();
    if (paper.isObject())
        for (const auto& [k, v] : paper.asObject()) {  // sorted(FIGURES.items())
            const Json census = figures.contains(k) ? figures[k] : Json();
            if (!m6::pyEq(census, v)) {
                Json d = Json::object();
                d["figure"] = Json(k);
                d["paper"] = v;
                d["census"] = census;
                diffs.push(d);
            }
        }
    Json primary = Json::object();
    primary["metric"] = Json("top-pick adherence pass rate per ranker; pools whose top picks differ in pass value");
    primary["estimate"] = Json(n ? pyRound(static_cast<double>(discordant) / static_cast<double>(n), 6) : 0.0);
    primary["discordant_pools"] = Json(discordant);
    primary["n_pools"] = Json(n);
    primary["by_ranker"] = byRanker;
    primary["mde"] = Json("not_applicable: census of a frozen set (no interval, no p)");
    Json top3 = Json::object();
    top3["observed"] = Json(ndObserved);
    top3["random_expected"] = Json(pyRound(xs::pySum(expected), 6));
    Json cmp = Json::object();
    cmp["made"] = Json(paper.isObject());
    cmp["differences"] = diffs;
    Json secondary = Json::object();
    secondary["by_pool"] = byPool;
    secondary["conflict_pools"] = Json(conflicts);
    secondary["composite_top3_nondominated"] = top3;
    secondary["paper_comparison"] = cmp;
    out.result["outcome"] = Json(diffs.size() ? "contrary" : "support");
    out.result["primary"] = primary;
    out.result["secondary"] = secondary;
    out.result["coverage"] = coverage;
    if (diffs.size()) out.result["reason"] = Json("paper figures differ from the census");
    return out;
}

}  // namespace

EntryDef e11Entry() {
    EntryDef e;
    e.id = "E11";
    e.summary = "selection comparison and missingness audit: 48 pools x 4 rankers of studio lab rank (MG-782)";
    Json rankers = Json::array();
    for (const char* r : kRankers) rankers.push(Json(r));
    Json blocks = Json::object();
    blocks["a"] = Json(1);
    blocks["b"] = Json(33);
    Json order = Json::array();
    order.push(Json("a"));
    order.push(Json("b"));
    Json sense = Json::object();
    for (const char* s : {"more", "less", "target"}) sense[s] = Json("max");
    e.constants = {
        {"RANKERS", rankers, false},
        {"SONGS", songsDefault(), true},
        {"BLOCKS", blocks, false},
        {"BLOCK_ORDER", order, false},
        {"POOL_SIZE", Json(32), true},
        {"SEED_BASE", Json(20261203), true},
        {"SENSE_DIRECTION", sense, false},
        {"SONG_DIR", Json("tests/fixtures/r6/main/songs"), false},
        {"SIDECAR_DIR", Json("tests/fixtures/r6/main/sidecars"), false},
    };
    e.methods = {"kendall_tau_b"};
    e.analyze = analyze;
    e.steps["pools"] = stepPools;
    return e;
}

}  // namespace mgevidence::entries
