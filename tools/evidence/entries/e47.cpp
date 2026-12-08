// E47 critique counterfactual fault recall (MG-803, R6-163; migrated by MG-941, Round 7 M4): the analysis of
// scripts/experiments/e47/analysis.py up to the R7 rewrite, ported literally over recorded studio results.
//
// The step list makes the old calls (catalog; one `studio critique counterfactual` per R6-004 song with the runner's
// first seed or 20261203) and lists them in steps.json. This file reads the recorded replies and returns the old
// result: per song, recall of critic@0.15 over its scored pairs minus the random-locator expectation; the one-sided
// exact Wilcoxon signed-rank test over the song differences (the sign test under the fallback), the Hodges-Lehmann
// shift with its song-resampling percentile bootstrap, the Wilcoxon MDE, the arm table, the per-class exact binomial
// raw p (exploratory family E47.secondary.*), the per-size rates, mock carry-through and RT-C05-1. It writes raw.json
// (C13). `entry step --step notes` gives the old ctx.log notes (songs without a scored primary pair).
#include "entry.h"
#include "m4common.h"
#include "pyjson.h"

#include "canonjson.h"
#include "midigenesis/analysis/experiment_stats.h"

#include <cmath>
#include <map>
#include <regex>
#include <set>

namespace mgevidence::entries {

namespace {

namespace xs = mg::xstats;
using mg::Json;
using m4::Call;
using m4::Reader;

Json object(std::initializer_list<std::pair<const char*, Json>> kv) {
    Json o = Json::object();
    for (const auto& [k, v] : kv) o[k] = v;
    return o;
}

const char* const kPrimary = "critic@0.15";

std::vector<std::string> deviations() {
    return {"E47 random-locator baseline: the exact expectation per pair (share of the song's bar-and-track places the "
            "planted window covers, from the MG-748 harness) instead of 1,000 permutations; the permutations estimate this "
            "value, so the primary is unchanged in expectation and free of permutation noise (lead decision D1, MG-803 "
            "plan)."};
}

std::vector<Constant> constants() {
    Json songs = Json::array();
    for (int n = 1; n <= 24; ++n) songs.push(Json((n < 10 ? "main-0" : "main-") + std::to_string(n)));
    Json sizes = Json::array();
    sizes.push(Json(std::int64_t{2}));
    sizes.push(Json(std::int64_t{8}));
    return {
        {"SONGS", songs, true},
        {"SONG_DIR", Json("tests/fixtures/r6/main/songs"), false},
        {"CLASSES", m4::strArray({"register_collision", "off_key_notes", "leap_insertion", "density_spike",
                                  "flattened_velocity", "bass_non_chord_tones"}), false},
        {"SIZES", sizes, false},
        {"ARMS", m4::strArray({"critic@0.10", "critic@0.15", "critic@0.25", "guard", "diagnose", "mock"}), false},
        {"PRIMARY", Json(kPrimary), false},
        {"RESAMPLES", Json(std::int64_t{10000}), true},
        {"BOOT_SEED", Json(std::int64_t{20261203}), false},
        {"ALPHA", Json(0.05), false},
        {"RT_C05_1_BAR", Json(0.25), false},
        {"BH_Q", Json(0.05), false},
        {"MAPPING_PIN", Json("tests/r6/e47/frozen-mapping.json"), false},
        {"DEVIATIONS", m4::strArray(deviations()), false},
    };
}

Json clean(const Json& x) {
    if (x.type() == Json::Type::Double && std::isnan(x.asDouble())) return Json();
    if (x.isArray()) {
        Json a = Json::array();
        for (const auto& v : x.asArray()) a.push(clean(v));
        return a;
    }
    if (x.isObject()) {
        Json o = Json::object();
        for (const auto& [k, v] : x.asObject()) o[k] = clean(v);
        return o;
    }
    return x;
}

bool truthy(const Json& v) {
    switch (v.type()) {
        case Json::Type::Null: return false;
        case Json::Type::Bool: return v.asBool();
        case Json::Type::Int: return v.asInt() != 0;
        case Json::Type::Double: return v.asDouble() != 0.0;
        case Json::Type::String: return !v.asString().empty();
        default: return v.size() != 0;
    }
}

struct Stats {
    EntryOutput& out;
    void log(const char* fn, const char* method) const {
        out.statsCalls.push(object({{"function", Json(fn)}, {"method", Json(method)}}));
    }
    Json rate(std::int64_t k, std::int64_t n) const {
        log("wilson", "wilson_ci");
        const auto [lo, hi] = xs::wilson(k, n);
        return object({{"k", Json(k)}, {"n", Json(n)},
                       {"rate", n ? Json(static_cast<double>(k) / static_cast<double>(n)) : Json()},
                       {"ci", Json(mg::JsonArray{Json(lo), Json(hi)})}});
    }
};

struct Pair {
    std::string song;
    Json cls, size, arms;
};

struct Run {
    std::vector<std::pair<std::string, Json>> songs;  // observed (song, result)
    std::vector<Json> coverage;
    std::set<std::string> mappingSeen;
    bool mappingNull = false;
    std::vector<Pair> rows;
    std::vector<Json> differences;
    std::vector<std::string> notes;
};

// The recorded calls up to the per-song differences (shared by `entry analyze` and `entry step --step notes`).
Run readRun(const EntryInput& in, const Reader& rd) {
    Run run;
    for (const auto& e : in.steps["songs"].asArray()) {
        const std::string song = e["song"].asString();
        const Call c = rd.call(e["call"]);
        if (!c.ok()) {
            rd.exclude(song, "recorded input " + c.refused);
            run.coverage.push_back(object({{"unit", Json(song)}, {"status", Json("excluded")}}));
            continue;
        }
        if (c.timeout || !c.env) {
            rd.exclude(song, c.timeout ? "timeout" : "crash exit " + c.codeText());
            run.coverage.push_back(object({{"unit", Json(song)}, {"status", Json("excluded")}}));
            continue;
        }
        if (c.code != 0 || !(*c.env)["ok"].asBool()) {
            const Json& code = (*c.env)["error"]["code"];
            const std::string err = truthy(code) ? m4::pyStr(code) : "exit " + c.codeText();
            rd.exclude(song, "refused " + err);
            run.coverage.push_back(object({{"unit", Json(song)}, {"status", Json("refused " + err)}}));
            continue;
        }
        const Json& res = rd.result(c, "critique counterfactual of " + song);
        const Json& m = need(res, "mapping_sha256", "result", c.path);
        if (m.isNull()) run.mappingNull = true;
        else run.mappingSeen.insert(m4::pyStr(m));
        std::map<std::string, std::int64_t> skipped;
        std::int64_t nskip = 0;
        const Json& pairs = needArray(res, "pairs", "result", c.path);
        for (const auto& p : pairs.asArray()) {
            if (need(p, "status", "result.pairs[]", c.path) == Json("scored")) {
                run.rows.push_back({song, need(p, "class", "result.pairs[]", c.path), need(p, "size", "result.pairs[]", c.path),
                                    truthy(p["arms"]) ? p["arms"] : Json::object()});
                continue;
            }
            const std::string why = truthy(p["reason"]) ? m4::pyStr(p["reason"]) : "unknown";
            ++skipped[why];
            ++nskip;
        }
        Json sk = Json::object();
        for (const auto& [k, v] : skipped) sk[k] = Json(v);
        run.coverage.push_back(object({{"unit", Json(song)}, {"status", Json("observed")},
                                       {"pairs", Json(static_cast<std::int64_t>(pairs.size()))}, {"skipped", Json(nskip)},
                                       {"skip_reasons", sk}}));
        run.songs.emplace_back(song, res);
    }
    for (const auto& [song, res] : run.songs) {
        std::vector<const Json*> prim;
        for (const auto& r : run.rows)
            if (r.song == song && r.arms[kPrimary]["status"] == Json("scored")) prim.push_back(&r.arms[kPrimary]);
        if (prim.empty()) {
            run.notes.push_back(song + ": no scored pair at " + kPrimary + "; not in the primary (construction, not a "
                                                                            "metric value)");
            continue;
        }
        std::int64_t k = 0;
        std::vector<double> bases;  // sum(a["baseline"] ...): CPython 3.12 compensated sum (pySum)
        for (const auto* a : prim) {
            k += truthy(need(*a, "mentioned", "arms." + std::string(kPrimary), song));
            bases.push_back(need(*a, "baseline", "arms." + std::string(kPrimary), song).asDouble());
        }
        const auto n = static_cast<double>(prim.size());
        const double base = xs::pySum(bases) / n;
        run.differences.push_back(object({{"song", Json(song)}, {"pairs", Json(static_cast<std::int64_t>(prim.size()))},
                                          {"mentioned", Json(k)}, {"recall", Json(static_cast<double>(k) / n)},
                                          {"baseline", Json(base)}, {"difference", Json(static_cast<double>(k) / n - base)}}));
    }
    return run;
}

Json stepNotes(const EntryInput& in) {
    EntryOutput scratch;
    const Run run = readRun(in, Reader{in, scratch});
    return object({{"notes", m4::strArray(run.notes)}});
}

void writeRaw(const EntryInput& in, EntryOutput& out, const Run& run, const Json& seed) {
    std::set<std::string> ran;
    for (const auto& [s, r] : run.songs) ran.insert(s);
    std::map<std::string, double> diff;
    for (const auto& d : run.differences) diff[d["song"].asString()] = d["difference"].asDouble();
    Json rows = Json::array();
    for (const auto& sj : in.c("SONGS").asArray()) {
        const std::string s = sj.asString();
        const auto it = diff.find(s);
        rows.push(rawRow(s, "random_locator", it == diff.end() ? std::nullopt : std::optional<double>(it->second), seed,
                         ran.count(s) > 0));
    }
    Json pre = Json::object();  // stats.RAW_LEVELS_HL
    for (const auto& [k, v] : std::vector<std::pair<const char*, const char*>>{
             {"aggregation", "seed_mean"}, {"zeros", "pratt"}, {"exclusions", "as_registered"}, {"unknown", "exclude"},
             {"test", "wilcoxon"}, {"interval", "percentile"}})
        pre[k] = Json(v);
    Json doc = object({{"schema", Json("mg.multiverse.raw/1")}, {"preregistered", pre},
                       {"skipped", m4::strArray({"aggregation"})}, {"reference", Json("random_locator")}, {"rows", rows}});
    if (!writeBytes(in.runDir / "raw.json", pyDumps(doc, 1) + "\n"))
        throw EvidenceError(kExitIo, "entry.io.write", "cannot write raw.json");
    out.written["raw.json"] = Json(*fileSha256(in.runDir / "raw.json"));
}

EntryOutput analyze(const EntryInput& in) {
    EntryOutput out;
    Reader rd{in, out};
    const Stats st{out};
    const Json& steps = in.steps;
    std::set<std::string> have;
    {
        const Call c = rd.call(steps["help_call"]);
        if (c.ok() && c.env && c.env->isObject() && (*c.env)["result"].isObject())
            for (const auto& cmd : needArray((*c.env)["result"], "commands", "result", c.path).asArray())
                have.insert(needString(cmd, "id", "result.commands[]", c.path).asString());
    }
    if (!have.count("critique counterfactual")) {
        out.result = object({{"outcome", Json("not_estimable")},
                             {"reason", Json("no `studio critique counterfactual` (MG-748) in this build")},
                             {"coverage", Json(mg::JsonArray{object({{"unit", Json("all songs")},
                                                                     {"status", Json("no_counterfactual_command")}})})}});
        return out;
    }
    const fs::path root = pathFromUtf8(needString(steps, "root", "steps", "steps.json").asString());
    const std::string pinPath = in.c("MAPPING_PIN").asString();
    const auto pinBytes = readBytes(root / pathFromUtf8(pinPath));
    std::string why;
    const auto pinDoc = pinBytes ? parseJson(*pinBytes, &why) : std::nullopt;
    if (!pinDoc) throw EvidenceError(kExitIo, "entry.io.input", "cannot read " + pinPath);
    const Json pin = (*pinDoc)["sha256"];
    const Json seed = steps["seed"];
    const Run run = readRun(in, rd);
    std::set<std::string> others = run.mappingSeen;
    others.erase(m4::pyStr(pin));
    if (!others.empty() || run.mappingNull) {
        std::vector<std::string> seen(run.mappingSeen.begin(), run.mappingSeen.end());
        if (run.mappingNull) seen.insert(seen.begin(), "");
        out.result = object({{"outcome", Json("not_estimable")},
                             {"reason", Json("the product's mapping sha256 differs from " + pinPath)},
                             {"mapping_sha256", m4::strArray(seen)},
                             {"coverage", Json(mg::JsonArray(run.coverage.begin(), run.coverage.end()))}});
        return out;
    }
    writeRaw(in, out, run, seed);
    if (run.differences.empty()) {
        out.result = object({{"outcome", Json("not_estimable")}, {"reason", Json("no song has a scored pair")},
                             {"coverage", Json(mg::JsonArray(run.coverage.begin(), run.coverage.end()))}});
        return out;
    }
    std::vector<double> diffs;
    for (const auto& d : run.differences) diffs.push_back(d["difference"].asDouble());
    const bool fallback = steps["context"]["fallback_active"].asBool();
    Json t;
    std::string test;
    if (fallback) {
        st.log("sign_test", "sign_test");
        t = xs::signTest(diffs);
        test = "sign_test";
    } else {
        st.log("wilcoxon_signed_rank", "wilcoxon_signed_rank_exact");
        t = xs::wilcoxonSignedRank(diffs);
        test = "wilcoxon_signed_rank_exact";
    }
    const Json pRaw = t["p_greater"];
    st.log("hodges_lehmann", "hodges_lehmann");
    const Json hl = xs::hodgesLehmann(diffs, static_cast<int>(in.c("RESAMPLES").asInt()),
                                      static_cast<std::uint64_t>(in.c("BOOT_SEED").asInt()));
    const double shift = hl["estimate"].asDouble();
    const double lo = hl["interval"].asArray()[0].asDouble(), hi = hl["interval"].asArray()[1].asDouble();
    Json mde, mdeUnit;
    {
        const std::size_t n = diffs.size();
        if (n < 2) {
            mdeUnit = Json("not_applicable: fewer than two song differences");
        } else {
            const double d = (1.6448536269514722 + 0.8416212335729143) / std::sqrt(static_cast<double>(n) * 3.0 / 3.141592653589793);
            const double m = xs::pySum(diffs) / static_cast<double>(n);  // sum(): CPython 3.12 compensated sum
            std::vector<double> sq;
            for (double x : diffs) sq.push_back((x - m) * (x - m));
            const double sd = std::sqrt(xs::pySum(sq) / static_cast<double>(n - 1));
            mde = Json(d * sd);
            mdeUnit = Json("recall points (d = " + m4::fixed(d, 3) + " SD of the song differences, SD " + m4::fixed(sd, 4) +
                           "; Wilcoxon ARE 3/pi, 80% power, one-sided alpha 0.05)");
        }
    }
    const double alpha = in.c("ALPHA").asDouble();
    std::string outcome;
    if (pRaw.isNumber() && pRaw.asDouble() < alpha && shift > 0) outcome = "support";
    else if (shift < 0 && hi == hi && hi < 0) outcome = "contrary";
    else outcome = "null";

    auto armPairs = [&](const std::string& arm) {
        std::vector<std::tuple<Json, Json, const Json*>> v;
        for (const auto& r : run.rows)
            if (r.arms[arm]["status"] == Json("scored")) v.emplace_back(r.cls, r.size, &r.arms[arm]);
        return v;
    };
    auto field = [](const Json* a, const char* key, const std::string& arm) -> const Json& {
        return need(*a, key, "arms." + arm, "the counterfactual pairs");
    };
    Json arms = Json::object();
    for (const auto& aj : in.c("ARMS").asArray()) {
        const std::string arm = aj.asString();
        const auto ps = armPairs(arm);
        std::int64_t k = 0, kp = 0, away = 0;
        std::vector<double> bases;
        for (const auto& [c, z, a] : ps) {
            const bool mentioned = truthy(field(a, "mentioned", arm));
            k += mentioned;
            bases.push_back(field(a, "baseline", arm).asDouble());
        }
        const double base = xs::pySum(bases);
        const Json recall = st.rate(k, static_cast<std::int64_t>(ps.size()));
        for (const auto& [c, z, a] : ps) kp += truthy(field(a, "mentioned", arm)) && truthy(field(a, "persisted", arm));
        const Json persistence = st.rate(kp, k);
        for (const auto& [c, z, a] : ps) away += truthy(field(a, "points_away", arm));
        const Json pointsAway = st.rate(away, static_cast<std::int64_t>(ps.size()));
        arms[arm] = object({{"recall", recall}, {"persistence", persistence},
                            {"mean_baseline", ps.empty() ? Json() : Json(base / static_cast<double>(ps.size()))},
                            {"points_away", pointsAway}, {"label", Json(arm == "mock" ? "mock" : "offline")}});
    }
    Json perClass = Json::object(), secondaries = Json::array();
    const auto primPairs = armPairs(kPrimary);
    for (const auto& cj : in.c("CLASSES").asArray()) {
        const std::string cls = cj.asString();
        std::int64_t k = 0, n = 0;
        std::vector<double> bases;
        for (const auto& [c, z, a] : primPairs)
            if (c == Json(cls)) {
                ++n;
                k += truthy(field(a, "mentioned", kPrimary));
                bases.push_back(field(a, "baseline", kPrimary).asDouble());
            }
        const Json baseJ = n ? Json(xs::pySum(bases) / static_cast<double>(n)) : Json();
        Json p;
        if (n) {
            st.log("binomial_exact", "exact_binomial");
            const Json b = xs::binomialExact(k, n, baseJ.asDouble());
            const Json& pg = b["p_greater"];
            p = (pg.isNumber() && std::isnan(pg.asDouble())) ? Json() : pg;
        }
        Json row = st.rate(k, n);
        row["mean_baseline"] = baseJ;
        perClass[cls] = row;
        secondaries.push(object({{"id", Json("E47.secondary.class." + cls)}, {"test", Json("exact_binomial (one-sided greater)")},
                                 {"k", Json(k)}, {"n", Json(n)}, {"baseline", baseJ}, {"p_raw", p}}));
    }
    Json perSize = Json::object();
    for (const auto& zj : in.c("SIZES").asArray()) {
        std::int64_t k = 0, n = 0;
        for (const auto& [c, z, a] : primPairs)
            if (z == zj) {
                ++n;
                k += truthy(field(a, "mentioned", kPrimary));
            }
        perSize[m4::pyStr(zj)] = st.rate(k, n);
    }
    std::int64_t same = 0, both = 0;
    for (const auto& r : run.rows)
        if (r.arms["mock"]["status"] == Json("scored") && r.arms[kPrimary]["status"] == Json("scored")) {
            ++both;
            const Json& x = need(r.arms["mock"], "mentioned", "arms.mock", "the counterfactual pairs");
            const Json& y = need(r.arms[kPrimary], "mentioned", "arms." + std::string(kPrimary), "the counterfactual pairs");
            same += (x.isNumber() || x.isBool()) && (y.isNumber() || y.isBool())
                        ? (x.isBool() ? x.asBool() : x.asDouble()) == (y.isBool() ? y.asBool() : y.asDouble())
                        : x == y;
        }
    const Json mockCarry = st.rate(same, both);
    const Json away = arms["diagnose"]["points_away"];
    const double bar = in.c("RT_C05_1_BAR").asDouble();
    Json threshold = Json::object();
    for (const char* a : {"critic@0.10", "critic@0.15", "critic@0.25"}) threshold[a] = arms[a]["recall"];
    Json secondary = object({
        {"per_class", perClass}, {"per_size", perSize}, {"persistence", arms[kPrimary]["persistence"]},
        {"guard", arms["guard"]["recall"]}, {"threshold_ablation", threshold}, {"mock_carry_through", mockCarry},
        {"rt_c05_1", object({{"points_away", away}, {"bar", in.c("RT_C05_1_BAR")},
                             {"upheld", Json(away["rate"].isNumber() && away["rate"].asDouble() > bar)}})},
        {"bh_family", Json("E47.secondary.* exploratory (q " + m4::pyStr(in.c("BH_Q")) +
                           "), applied to the raw p in R6-090; secondaries never move a claim")},
    });
    static const std::regex pKey(R"(p|p_\w+|\w+_p)");
    Json detail = Json::object();
    for (const auto& [k, v] : t.asObject())
        if (!std::regex_match(k, pKey)) detail[k] = v;
    const std::int64_t nd = static_cast<std::int64_t>(run.differences.size());
    Json primary = object({
        {"metric", Json("per-song recall at threshold 0.15 minus the random-locator expectation (" + std::to_string(nd) +
                        " songs)")},
        {"estimate", Json(shift)}, {"interval", Json(mg::JsonArray{Json(lo), Json(hi)})},
        {"interval_method", Json("percentile bootstrap over songs (" + m4::pyStr(in.c("RESAMPLES")) + ", seed " +
                                 m4::pyStr(in.c("BOOT_SEED")) + ")")},
        {"p_raw", pRaw}, {"test", Json(test)}, {"sided", Json("one-sided greater")}, {"n", Json(nd)},
        {"mde", mde}, {"mde_unit", mdeUnit}, {"test_detail", detail},
    });
    Json res = object({
        {"outcome", Json(outcome)}, {"primary", primary},
        {"song_differences", Json(mg::JsonArray(run.differences.begin(), run.differences.end()))}, {"arms", arms},
        {"secondary", secondary}, {"secondaries", secondaries}, {"mapping_sha256", pin}, {"seed", seed},
        {"coverage", Json(mg::JsonArray(run.coverage.begin(), run.coverage.end()))}, {"cost_usd", Json(0.0)},
        {"persistence_note", Json("post-fix persistence (secondary) is read beside the outcome: E47's contrary consequence "
                                  "also names a critic that keeps flagging fixed faults")},
    });
    if (outcome == "null") res["reason"] = Json("no location advantage distinguished at the stated MDE (margin: not declared)");
    out.result = clean(res);
    return out;
}

}  // namespace

EntryDef e47Entry() {
    EntryDef e;
    e.id = "E47";
    e.summary = "critique counterfactual fault recall (MG-803, R6-163; migrated by MG-941)";
    e.constants = constants();
    e.methods = {"wilcoxon_signed_rank_exact", "sign_test (fallback)", "hodges_lehmann", "percentile_bootstrap_ci",
                 "wilson_ci", "exact_binomial"};
    e.deviations = deviations();
    e.analyze = analyze;
    e.steps = {{"notes", stepNotes}};
    return e;
}

}  // namespace mgevidence::entries
