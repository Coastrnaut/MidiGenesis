// E01 X1b local determinism census and /fp ablation (MG-772, R6-022; migrated by MG-939, Round 7 M3): the analysis of
// scripts/experiments/e01/analysis.py up to the R7 rewrite, ported literally over recorded studio results.
//
// The step list checks binaries and catalogs, reads the build labels (`reproduce`), realises every census unit with
// `studio snapshot` in four arms and the five RT-C20-1 perturbations (the old calls and process options), and makes one
// declared `studio smf diff --what events` (MG-917, the old smf.first_difference) per compared pair whose two files
// were realised. This file reads those recorded results: byte identity from the snapshot's output.sha256 (the old byte
// equality), mismatch rows with the diff's first difference (engine = its track name), hash tables with build-label
// headers, rates, by-engine counts, RT-C20-1, metric identity and the outcome.
#include "entry.h"
#include "m3common.h"
#include "pyjson.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <optional>

namespace mgevidence::entries {

namespace {

using mg::Json;
using m3::Call;
using m3::Reader;

Json row3(const char* a, const char* b, const char* c) { return m3::strArray({a, b, c}); }

std::vector<Constant> constants() {
    Json songs = Json::array();
    for (int n = 1; n <= 24; ++n) {
        char buf[16];
        std::snprintf(buf, sizeof buf, "main-%02d", n);
        songs.push(Json(buf));
    }
    Json arms = Json::array();
    arms.push(row3("release", "release", "midigenesis_ws"));
    arms.push(row3("release-repeat", "release", "midigenesis_ws"));
    arms.push(row3("core-release", "core-release", "midigenesis_studio_core"));
    arms.push(row3("fp-fast-probe", "fp-fast-probe", "midigenesis_ws"));
    auto pert = [](Json env, bool cwd, bool spaced) {
        Json a = Json::array();
        a.push(std::move(env));
        a.push(Json(cwd));
        a.push(Json(spaced));
        return a;
    };
    Json p = Json::object();
    p["cwd"] = pert(Json::object(), true, false);
    Json e = Json::object();
    e["MG_E01_PERTURBATION"] = Json("1");
    e["TMP_E01_EXTRA"] = Json(std::string(64, 'x'));
    p["env"] = pert(e, false, false);
    Json l = Json::object();
    l["LANG"] = Json("de_DE.UTF-8");
    l["LC_ALL"] = Json("de_DE.UTF-8");
    p["locale"] = pert(l, false, false);
    Json t = Json::object();
    t["NUMBER_OF_PROCESSORS"] = Json("1");
    t["OMP_NUM_THREADS"] = Json("1");
    p["threads"] = pert(t, false, false);
    p["space_path"] = pert(Json::object(), false, true);
    return {
        {"ENGINE_DIRS", m3::strArray({"tests/fixtures/mgl/corpus/songs", "tests/fixtures/mgl/corpus/exercises",
                                      "tests/fixtures/mgl/genres"}), true},
        {"SONGS", Json("tests/fixtures/r6/main/songs"), false},
        {"SONG_IDS", songs, true},
        {"N_SEEDS", Json(std::int64_t{3}), true},
        {"COMMANDS", m3::strArray({"snapshot", "metrics", "reproduce"}), false},
        {"ARMS", arms, false},
        {"DECISIVE", m3::strArray({"release", "release-repeat", "core-release"}), false},
        {"PERTURBATIONS", p, false},
        // the insertion order of the old PERTURBATIONS dict (a JSON object is printed sorted)
        {"PERTURBATION_ORDER", m3::strArray({"cwd", "env", "locale", "threads", "space_path"}), false},
    };
}

struct Real {
    std::string status;
    std::optional<std::string> sha;  // the old bytes: present when observed
};

struct E01 {
    const EntryInput& in;
    EntryOutput& out;
    Reader rd{in, out};

    // `realise`: timeout, a non-zero exit without an envelope, or exit 1 is excluded; another failure or no file refused
    Real realise(const Json& cell, const std::string& unit) {
        const Call c = rd.call(cell["call"], unit);
        if (!c.refused.empty()) {
            rd.exclude(unit, "recorded input " + c.refused);
            out.technicalFailures.push(technicalFailure(c.path, c.refused));
            return {"excluded:recorded_input", std::nullopt};
        }
        if (c.timeout()) {
            rd.exclude(unit, "timeout");
            return {"excluded:timeout", std::nullopt};
        }
        const std::string n = std::to_string(c.code());
        if ((c.code() != 0 && !c.env) || c.code() == 1) {
            rd.exclude(unit, "crash exit " + n);
            return {"excluded:exit " + n, std::nullopt};
        }
        if (c.code() != 0 || !cell["file"].asBool()) return {"refused:exit " + n, std::nullopt};
        const Json& r = rd.result(c, "snapshot " + unit);
        return {"observed", needString(needObject(r, "output", "result", c.path), "sha256", "result.output", c.path).asString()};
    }

    // the mismatch row of a compared pair (null when the bytes are identical); the diff call gives the first difference
    Json compare(const std::string& a, const std::string& b, const std::string& arm, const Json& unit, const Json& seed,
                 const Json& diffCall) {
        if (a == b) return Json();
        const Call c = rd.call(diffCall, "smf diff");
        if (!c.refused.empty())
            throw EvidenceError(kExitRefused, "entry.refused." + c.refused, "smf diff: " + c.refused + " " + c.path);
        if (c.timeout() || c.code() != 0)
            throw EvidenceError(kExitValidation, "entry.validation.smf_diff", "smf diff did not succeed in " + c.path);
        const Json& first = need(rd.result(c, "smf diff"), "first_difference", "result", c.path);
        Json row = Json::object();
        row["unit"] = unit["unit"];
        row["kind"] = unit["kind"];
        row["seed"] = seed;
        row["arms"] = m3::strArray({"release", arm});
        row["sha256"] = m3::strArray({a, b});
        row["engine"] = first.isObject() ? need(first, "track_name", "result.first_difference", c.path) : Json();
        row["first_difference"] = first;
        return row;
    }
};

std::string label(const Json& l, const char* k) { return l[k].isString() ? l[k].asString() : std::string("unknown"); }
std::string pyStr(const Json& v) { return v.isString() ? v.asString() : std::string("None"); }  // f"{engine}" of a track name or None

Json rateOf(std::int64_t n, std::int64_t d) {
    return d ? Json(pyRound(static_cast<double>(n) / static_cast<double>(d), 6)) : Json();
}

EntryOutput analyze(const EntryInput& in) {
    EntryOutput out;
    E01 x{in, out};
    const Json& steps = in.steps;
    Json& res = out.result;
    std::vector<std::string> have = m3::strList(need(steps, "have", "steps", "steps.json"));
    auto has = [&](const std::string& c) { return std::find(have.begin(), have.end(), c) != have.end(); };
    if (!has("release") || !has("core-release")) {
        std::vector<std::string> missing;
        for (const char* c : {"core-release", "release"})
            if (!has(c)) missing.push_back(c);
        std::sort(missing.begin(), missing.end());
        std::string list;
        Json cov = Json::array();
        for (const auto& m : missing) {
            list += (list.empty() ? "" : ", ") + m;
            Json r = Json::object();
            r["arm"] = Json(m);
            r["status"] = Json("no_binaries");
            cov.push(r);
        }
        res["outcome"] = Json("not_estimable");
        res["reason"] = Json("no binaries for configuration(s) " + list);
        res["coverage"] = cov;
        return out;
    }
    // catalogs, in the old order (one per arm whose configuration is present; the first gap ends the analysis)
    for (const auto& cat : needArray(steps, "catalogs", "steps", "steps.json").asArray()) {
        const Call c = x.rd.call(cat["call"], "catalog");
        if (!c.refused.empty())
            throw EvidenceError(kExitRefused, "entry.refused." + c.refused, "studio --help: " + c.refused + " " + c.path);
        std::vector<std::string> ids;
        if (!c.timeout() && c.code() == 0 && c.env)
            for (const auto& cmd : needArray(x.rd.result(c, "--help"), "commands", "result", c.path).asArray())
                ids.push_back(needString(cmd, "id", "result.commands[]", c.path).asString());
        std::vector<std::string> miss;
        for (const auto& k : m3::strList(in.c("COMMANDS")))
            if (std::find(ids.begin(), ids.end(), k) == ids.end()) miss.push_back(k);
        if (!miss.empty()) {
            std::string list;
            Json cov = Json::array();
            for (const auto& m : miss) {
                list += (list.empty() ? "" : ", ") + m;
                Json r = Json::object();
                r["arm"] = cat["cfg"];
                r["status"] = Json("missing " + m);
                cov.push(r);
            }
            res["outcome"] = Json("not_estimable");
            res["reason"] = Json(cat["prog"].asString() + " (" + cat["cfg"].asString() + ") has no studio " + list);
            res["coverage"] = cov;
            return out;
        }
    }
    Json labels = Json::object();
    for (const auto& l : needArray(steps, "labels", "steps", "steps.json").asArray()) {
        const Call c = x.rd.call(l["call"], "reproduce");
        if (!c.refused.empty())
            throw EvidenceError(kExitRefused, "entry.refused." + c.refused, "reproduce: " + c.refused + " " + c.path);
        Json b = Json::object();
        if (!c.timeout() && c.code() == 0 && c.env) b = needObject(x.rd.result(c, "reproduce"), "build", "result", c.path);
        labels[l["cfg"].asString()] = b;
    }
    const auto nSeeds = static_cast<std::size_t>(in.c("N_SEEDS").asInt());
    Json seeds = Json::array();
    for (const auto& s : in.steps["context"]["seeds"].asArray())
        if (seeds.size() < nSeeds) seeds.push(s);
    std::vector<std::string> decisive = m3::strList(in.c("DECISIVE"));
    Json coverage = Json::array(), mismatches = Json::array(), pertRows = Json::array(), metricRows = Json::array();
    std::map<std::string, Json> tables;
    for (const auto& h : have) tables[h] = Json::array();
    std::map<std::string, std::pair<std::int64_t, std::int64_t>> pairs;  // arm -> (identical, compared)
    std::int64_t nEngine = 0, nSong = 0;
    const auto& units = needArray(steps, "units", "steps", "steps.json").asArray();
    for (const auto& u : units) {
        nEngine += u["kind"].asString() == "engine_fixture";
        nSong += u["kind"].asString() == "r6_song";
        const auto& cells = u["seeds"].asArray();
        if (cells.size() != seeds.size())
            throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json units[].seeds do not follow N_SEEDS");
        for (std::size_t si = 0; si < cells.size(); ++si) {
            const Json& sc = cells[si];
            const Json& seed = seeds.asArray()[si];
            std::map<std::string, std::optional<std::string>> data;
            for (const auto& arm : in.c("ARMS").asArray()) {
                const std::string a = arm.asArray()[0].asString(), cfg = arm.asArray()[1].asString();
                if (!has(cfg)) continue;
                const Real r = x.realise(sc["arms"][a], a + "|-|" + u["unit"].asString() + "|" + std::to_string(seed.asInt()));
                data[a] = r.sha;
                if (std::find(decisive.begin(), decisive.end(), a) != decisive.end() || r.status != "observed") {
                    Json c = Json::object();
                    c["unit"] = u["unit"];
                    c["seed"] = seed;
                    c["arm"] = Json(a);
                    c["status"] = Json(r.status);
                    coverage.push(c);
                }
                if (r.sha && a != "release-repeat") {
                    Json t = Json::object();
                    t["unit"] = u["unit"];
                    t["kind"] = u["kind"];
                    t["seed"] = seed;
                    t["sha256"] = Json(*r.sha);
                    tables[cfg].push(t);
                }
            }
            const auto ref = data.count("release") ? data["release"] : std::nullopt;
            for (const char* a : {"release-repeat", "core-release", "fp-fast-probe"}) {
                const auto other = data.count(a) ? data[a] : std::nullopt;
                if (ref && other) {
                    auto& p = pairs[a];
                    ++p.second;
                    p.first += *ref == *other;
                    const Json row = x.compare(*ref, *other, a, u, seed, sc["diffs"][a]);
                    if (!row.isNull()) mismatches.push(row);
                }
            }
            if (ref) {
                const auto& perts = sc["perturbations"].asArray();
                const auto order = m3::strList(in.c("PERTURBATION_ORDER"));
                if (perts.size() != order.size())
                    throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json perturbations do not follow PERTURBATIONS");
                for (std::size_t k = 0; k < order.size(); ++k) {
                    const Json& pc = perts[k];
                    const std::string name = order[k];
                    const Real r = x.realise(pc, "release|" + name + "|" + u["unit"].asString() + "|" + std::to_string(seed.asInt()));
                    Json row;
                    if (r.sha) row = x.compare(*ref, *r.sha, "perturbation:" + name, u, seed, pc["diff"]);
                    Json pr = Json::object();
                    pr["unit"] = u["unit"];
                    pr["seed"] = seed;
                    pr["perturbation"] = Json(name);
                    pr["status"] = Json(r.status);
                    pr["identical"] = Json(r.sha.has_value() && row.isNull());
                    pertRows.push(pr);
                    if (!row.isNull()) mismatches.push(row);
                }
            }
            std::vector<std::optional<Json>> values;
            for (const char* cfg : {"release", "core-release"}) {
                const Call c = x.rd.call(sc["metrics"][cfg], "metrics");
                if (!c.refused.empty())
                    throw EvidenceError(kExitRefused, "entry.refused." + c.refused, "metrics: " + c.refused + " " + c.path);
                std::optional<Json> v;
                if (!c.timeout() && c.code() == 0) {
                    const Json& val = need(x.rd.result(c, "metrics"), "values", "result", c.path);
                    if (!val.isNull()) v = val;
                }
                values.push_back(v);
            }
            const bool observed = values[0] && values[1];
            Json mr = Json::object();
            mr["unit"] = u["unit"];
            mr["seed"] = seed;
            mr["observed"] = Json(observed);
            mr["identical"] = Json(observed && m3::pyEq(*values[0], *values[1]));
            metricRows.push(mr);
        }
    }
    for (const auto& [cfg, rows] : tables) {
        const Json& l = labels[cfg];
        std::string text = "# E01 hash table, configuration " + cfg + "\n# compiler " + label(l, "compiler") + ", fp " +
                           label(l, "fpMode") + ", build " + label(l, "buildType") + ", engine " + label(l, "engineVersion") +
                           "\nunit\tkind\tseed\tsha256\n";
        for (const auto& r : rows.asArray())
            text += r["unit"].asString() + "\t" + r["kind"].asString() + "\t" + std::to_string(r["seed"].asInt()) + "\t" +
                    r["sha256"].asString() + "\n";
        const std::string name = "hashes-" + cfg + ".tsv";
        if (!writeText(in.runDir / name, text)) throw EvidenceError(kExitIo, "entry.io.write", "cannot write " + name);
        out.written[name] = Json(*fileSha256(in.runDir / name));
    }
    writeRunJson(in, out, "mismatches.json", mismatches);
    auto pairRate = [&](const std::string& arm) {
        const auto p = pairs.count(arm) ? pairs[arm] : std::pair<std::int64_t, std::int64_t>{0, 0};
        Json r = Json::object();
        r["identical"] = Json(p.first);
        r["compared"] = Json(p.second);
        r["rate"] = rateOf(p.first, p.second);
        return r;
    };
    const Json primary = pairRate("core-release"), repeat = pairRate("release-repeat");
    Json fp;
    if (has("fp-fast-probe")) {
        fp = pairRate("fp-fast-probe");
    } else {
        fp = Json::object();
        fp["status"] = Json("not_estimable");
        fp["reason"] = Json("no fp-fast-probe binaries");
    }
    std::map<std::string, std::int64_t> byEngine;
    for (const auto& m : mismatches.asArray()) ++byEngine[m["arms"].asArray()[1].asString() + "|" + pyStr(m["engine"])];
    Json counter = Json::array();
    std::int64_t realisations = 0;
    for (const auto& p : pertRows.asArray()) {
        if (p["status"].asString() != "observed") continue;
        ++realisations;
        if (!p["identical"].asBool()) {
            Json c = Json::object();
            for (const char* k : {"unit", "seed", "perturbation"}) c[k] = p[k];
            counter.push(c);
        }
    }
    std::int64_t mObs = 0, mSame = 0;
    for (const auto& m : metricRows.asArray())
        if (m["observed"].asBool()) {
            ++mObs;
            mSame += m["identical"].asBool();
        }
    Json secondary = Json::object();
    secondary["repeat_identity"] = repeat;
    secondary["fp_fast_identity"] = fp;
    Json mi = Json::object();
    mi["identical"] = Json(mSame);
    mi["compared"] = Json(mObs);
    mi["rate"] = rateOf(mSame, mObs);
    mi["note"] = Json("metric values are diagnostics compared for identity only");
    secondary["metric_identity"] = mi;
    Json be = Json::object();
    for (const auto& [k, n] : byEngine) be[k] = Json(n);
    secondary["mismatches_by_engine"] = be;
    secondary["mismatches"] = mismatches;
    Json rt = Json::object();
    rt["upheld"] = Json(counter.size() > 0);
    std::vector<std::string> names = m3::strList(in.c("PERTURBATION_ORDER"));
    std::sort(names.begin(), names.end());
    rt["perturbations"] = m3::strArray(names);
    rt["realisations"] = Json(realisations);
    rt["counterexamples"] = counter;
    secondary["rt_c20_1"] = rt;
    secondary["build_labels"] = labels;
    Json uc = Json::object();
    uc["engine_fixtures"] = Json(nEngine);
    uc["r6_songs"] = Json(nSong);
    uc["seeds"] = seeds;
    secondary["units"] = uc;
    secondary["authorship"] = Json("the R6-004 songs are LLM-written plans (Claude Code agent session, MG-659)");
    std::int64_t unobserved = 0;
    for (const auto& c : coverage.asArray())
        unobserved += std::find(decisive.begin(), decisive.end(), c["arm"].asString()) != decisive.end() &&
                      c["status"].asString() != "observed";
    if (unobserved) {
        res["outcome"] = Json("not_estimable");
        res["reason"] = Json("incomplete census: " + std::to_string(unobserved) + " realisation(s) not observed");
        res["coverage"] = coverage;
        res["secondary"] = secondary;
        return out;
    }
    const bool support = primary["rate"].isNumber() && primary["rate"].asDouble() == 1.0 && repeat["rate"].isNumber() &&
                         repeat["rate"].asDouble() == 1.0;
    Json pj = Json::object();
    pj["metric"] = Json("SMF sha256 identity rate release vs core-release");
    pj["estimate"] = primary["rate"];
    pj["identical"] = primary["identical"];
    pj["n_units"] = primary["compared"];
    pj["mde"] = Json("not_applicable: census of a frozen set (no interval, no p)");
    res["outcome"] = Json(support ? "support" : "contrary");
    res["primary"] = pj;
    res["secondary"] = secondary;
    res["coverage"] = coverage;
    if (!support) {
        std::vector<const Json*> bad;
        for (const auto& m : mismatches.asArray()) {
            const std::string a = m["arms"].asArray()[1].asString();
            if (a == "core-release" || a == "release-repeat") bad.push_back(&m);
        }
        std::string list;
        for (std::size_t k = 0; k < bad.size() && k < 10; ++k) {
            const Json& m = *bad[k];
            list += (list.empty() ? "" : ", ") + m["unit"].asString() + "/s" + std::to_string(m["seed"].asInt()) + " " +
                    m["arms"].asArray()[1].asString() + " (" + pyStr(m["engine"]) + ")";
        }
        res["reason"] = Json(std::to_string(bad.size()) + " mismatch(es): " + list);
    }
    return out;
}

}  // namespace

EntryDef e01Entry() {
    EntryDef e;
    e.id = "E01";
    e.summary = "X1b local determinism census and /fp ablation (MG-772, R6-022; migrated by MG-939)";
    e.constants = constants();
    e.methods = {"census (counts and proportions)"};
    e.deviations = {};
    e.analyze = analyze;
    return e;
}

}  // namespace mgevidence::entries
