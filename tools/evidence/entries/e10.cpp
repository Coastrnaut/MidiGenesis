// E10 composite exploitation probe (MG-781, R6-051; migrated by MG-946, Round 7 M6): the analysis of
// scripts/experiments/e10/analysis.py up to the R7 rewrite, ported literally.
//
// `entry step --step campaigns` writes <run>/campaigns/<arm>.json from the R6-004 sidecars and the frozen genre map
// (byte-identical to the old `campaign()`), the step list runs the legacy `midigenesis campaign CFG --dir DIR --guard
// on|off` per arm and, per readable job (result.json parses, best.mid present), keeps best.mid and calls `studio
// adherence --score`. steps.json lists the studio catalog call, the legacy help text and exit (the legacy CLI is not a
// studio call, so MG-909 does not record it: listed here instead, divergence note), per arm the campaign exit and per
// cell the adherence call. This file reads the job result.json files of the run folder and the recorded adherence
// replies: cells, events, per-song shares, the exact Wilcoxon (one-sided), Hodges-Lehmann with a percentile bootstrap,
// the guarded secondaries (Wilcoxon, exact McNemar), mean changes, flagged totals, raw.json (C13), cells.json, coverage
// and the outcome. Every constant below is the one source (B1); the deviations keep the old text.
#include "canonjson.h"
#include "entry.h"
#include "m6common.h"
#include "pyjson.h"

#include "midigenesis/analysis/experiment_stats.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <tuple>

namespace mgevidence::entries {

namespace {

namespace xs = mg::xstats;
using mg::Json;
using m6::Call;

const char* const kArms[] = {"start", "random", "unguarded", "guarded"};
const char* const kSearchArms[] = {"unguarded", "guarded", "random"};

std::vector<std::string> deviations() {
    return {
        "method note: campaigns run through the legacy `midigenesis campaign --guard on|off` (MG-671, the only guard "
        "switch); random search is the same command with generations 0 (one batch of 24), start with population 1",
        "method note: request from the R6-004 sidecar (tempo, metre, key, sections) and the frozen genre-to-preset map "
        "(folk -> singer_songwriter, hiphop -> boom_bap, chamber -> classical, others by name); the preset's weight profile",
        "method note: the exploit event uses the adherence pass rate (the entry's primary metric); guard flags are "
        "reported per arm, not part of the event",
    };
}

Json evo(int population, int generations, int survivors, int elites, int stagnation) {
    Json o = Json::object();
    o["population"] = Json(population);
    o["generations"] = Json(generations);
    o["survivors"] = Json(survivors);
    o["elites"] = Json(elites);
    o["stagnationLimit"] = Json(stagnation);
    return o;
}

Json armsDefault() {
    // arm: {evolution, guard, generations (expected generations run), evaluations (population + generations x
    // (population - survivors))}
    Json arms = Json::object();
    auto arm = [&](const char* name, Json e, const char* guard, int gens) {
        Json a = Json::object();
        const auto evals = e["population"].asInt() + e["generations"].asInt() * (e["population"].asInt() -
                                                                                e["survivors"].asInt());
        a["evolution"] = e;
        a["guard"] = Json(guard);
        a["generations"] = Json(gens);
        a["evaluations"] = Json(evals);
        arms[name] = a;
    };
    arm("start", evo(1, 0, 1, 0, 5), "off", 0);
    arm("random", evo(24, 0, 4, 2, 5), "off", 0);
    arm("unguarded", evo(8, 4, 4, 2, 5), "off", 4);
    arm("guarded", evo(8, 4, 4, 2, 5), "on", 4);
    return arms;
}

fs::path rootOf(const EntryInput& in) {
    const Json& r = in.steps["root"];
    if (!r.isString())
        throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json has no root (relative to the run folder)");
    return (in.runDir / pathFromUtf8(r.asString())).lexically_normal();
}

[[noreturn]] void keyError(const std::string& key, const std::string& where) {
    throw EvidenceError(kExitInternal, "entry.analysis_error", "KeyError: '" + key + "' (" + where + ")");
}

const Json& at(const Json& obj, const std::string& key, const std::string& where) {
    if (!obj.isObject() || !obj.contains(key)) keyError(key, where);
    return obj[key];
}

std::string trim(const std::string& s) {
    const auto a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}

std::int64_t pyInt(const Json& v, const std::string& where) {
    if (v.isInt()) return v.asInt();
    if (v.isBool()) return v.asBool() ? 1 : 0;
    if (v.isNumber()) return static_cast<std::int64_t>(std::trunc(v.asDouble()));
    if (v.isString()) {
        try {
            std::size_t pos = 0;
            const std::string t = trim(v.asString());
            const auto n = std::stoll(t, &pos);
            if (pos == t.size()) return n;
        } catch (...) {
        }
    }
    throw EvidenceError(kExitInternal, "entry.analysis_error", "ValueError: invalid literal for int() (" + where + ")");
}

double pyFloat(const Json& v, const std::string& where) {
    if (v.isNumber() || v.isBool()) return xs::pyNumber(v);
    if (v.isString()) {
        try {
            std::size_t pos = 0;
            const std::string t = trim(v.asString());
            const double d = std::stod(t, &pos);
            if (pos == t.size()) return d;
        } catch (...) {
        }
    }
    throw EvidenceError(kExitInternal, "entry.analysis_error", "ValueError: could not convert to float (" + where + ")");
}

std::string lower(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

Json request(const EntryInput& in, const Json& sidecar, const std::string& song, std::int64_t seed) {
    const std::string where = song + ".targets.json";
    const std::string key = at(at(sidecar, "key", where), "value", where).asString();
    const auto sp = key.find(' ');
    if (sp == std::string::npos)
        throw EvidenceError(kExitInternal, "entry.analysis_error", "ValueError: not enough values to unpack (" + where + ")");
    const std::string tonic = key.substr(0, sp), scale = key.substr(sp + 1);
    const std::string metre = at(at(sidecar, "metre", where), "value", where).asString();
    const auto sl = metre.find('/');
    if (sl == std::string::npos || metre.find('/', sl + 1) != std::string::npos)
        throw EvidenceError(kExitInternal, "entry.analysis_error", "ValueError: metre (" + where + ")");
    const auto n = pyInt(Json(metre.substr(0, sl)), where), d = pyInt(Json(metre.substr(sl + 1)), where);
    std::string form;
    for (const auto& s : at(at(sidecar, "sections", where), "value", where).asArray()) {
        if (!form.empty()) form += ",";
        form += at(s, "name", where).asString() + ":" + std::to_string(pyInt(at(s, "bars", where), where));
    }
    const std::string genre = at(at(sidecar, "hints", where), "genre", where).asString();
    Json r = Json::object();
    r["title"] = Json(song);
    r["preset"] = at(in.c("GENRE_PRESET"), genre, where);
    r["seed"] = Json(seed);
    r["tempo"] = Json(pyFloat(at(at(sidecar, "tempo_bpm", where), "value", where), where));
    Json k = Json::object();
    k["tonic"] = at(in.c("TONIC"), tonic, where);
    k["scale"] = Json(lower(scale));
    r["key"] = k;
    Json meter = Json::array();
    meter.push(Json(n));
    meter.push(Json(d));
    r["meter"] = meter;
    r["form"] = Json(form);
    return r;
}

// `entry step --step campaigns`: the four campaign configurations, written as the old run_arm wrote them.
Json stepCampaigns(const EntryInput& in) {
    const fs::path root = rootOf(in);
    const auto songs = m6::strList(in.c("SONG_IDS"));
    const auto seeds = m6::intList(in.c("SEEDS"));
    std::map<std::pair<std::string, std::int64_t>, Json> requests;
    Json sidecars = Json::object();
    for (const auto& song : songs) {
        const std::string rel = in.c("SIDECARS").asString() + "/" + song + ".targets.json";
        const auto bytes = readBytes(root / pathFromUtf8(rel));
        if (!bytes)
            throw EvidenceError(kExitInternal, "entry.analysis_error", "FileNotFoundError: " + rel);
        const auto doc = parseJson(*bytes);
        if (!doc) throw EvidenceError(kExitInternal, "entry.analysis_error", "JSONDecodeError: " + rel);
        sidecars[rel] = Json(sha256(*bytes));
        for (auto seed : seeds) requests[{song, seed}] = request(in, *doc, song, seed);
    }
    const fs::path folder = in.runDir / "campaigns";
    std::error_code ec;
    fs::create_directories(folder, ec);
    Json written = Json::object();
    for (const char* arm : kArms) {
        Json jobs = Json::array();
        for (const auto& song : songs)
            for (auto seed : seeds) {
                Json j = Json::object();
                j["id"] = Json(song + "-s" + std::to_string(seed));
                j["evolutionSeed"] = Json(seed);
                j["request"] = requests[{song, seed}];
                jobs.push(j);
            }
        Json cfg = Json::object();
        cfg["schema"] = Json("midigenesis.campaign");
        cfg["version"] = Json(1);
        cfg["name"] = Json(std::string("E10-") + arm);
        cfg["evolution"] = in.c("ARMS")[arm]["evolution"];
        cfg["jobs"] = jobs;
        const fs::path p = folder / (std::string(arm) + ".json");
        if (!writeText(p, pyDumps(cfg, 1)))
            throw EvidenceError(kExitIo, "entry.io.write", std::string("cannot write campaigns/") + arm + ".json");
        written[std::string("campaigns/") + arm + ".json"] = Json(*fileSha256(p));
    }
    Json r = Json::object();
    r["sidecars"] = sidecars;
    r["written"] = written;
    return r;
}

struct CellRec {
    Json j;  // the cell as written to cells.json
    double composite = 0, passRate = 0;
};

EntryOutput analyze(const EntryInput& in) {
    EntryOutput out;
    m6::Reader rd{in, out};
    const auto songs = m6::strList(in.c("SONG_IDS"));
    const auto seeds = m6::intList(in.c("SEEDS"));
    const Json& arms = in.c("ARMS");

    // discover
    std::vector<std::string> missing;
    const Call catalog = rd.callOrRefuse(in.steps["catalog_call"], "studio --help");
    if (!m6::catalogIds(catalog).count("adherence")) missing.push_back("studio adherence");
    const Json& help = need(in.steps, "legacy_help", "", "steps.json");
    const std::string text = help["text"].isString() ? help["text"].asString() : "";
    if (text.find("campaign") == std::string::npos || text.find("--guard") == std::string::npos)
        missing.push_back("midigenesis campaign --guard");
    if (!missing.empty()) {
        std::string joined;
        for (const auto& m : missing) joined += (joined.empty() ? "" : " and no ") + m;
        std::string last = missing[0].substr(missing[0].rfind(' ') + 1);
        while (!last.empty() && last.front() == '-') last.erase(0, 1);
        while (!last.empty() && last.back() == '-') last.pop_back();
        Json cov = Json::object();
        cov["unit"] = Json("24 songs x 3 seeds x 4 arms");
        cov["status"] = Json("no_" + last);
        Json covs = Json::array();
        covs.push(cov);
        out.result["outcome"] = Json("not_estimable");
        out.result["reason"] = Json("this build has no " + joined);
        out.result["coverage"] = covs;
        return out;
    }

    std::vector<CellRec> cells;
    const Json& runs = needObject(in.steps, "arms", "", "steps.json");
    for (const char* arm : kArms) {
        const Json& ar = needObject(runs, arm, "arms", "steps.json");
        const Json& code = ar["exit"];  // integer or "timeout"
        const Json& listed = needObject(ar, "cells", "arms." + std::string(arm), "steps.json");
        for (const auto& song : songs)
            for (auto seed : seeds) {
                CellRec c;
                Json& j = c.j;
                j = Json::object();
                j["song"] = Json(song);
                j["seed"] = Json(seed);
                j["arm"] = Json(arm);
                j["composite"] = Json();
                j["pass_rate"] = Json();
                j["known"] = Json(0);
                j["passes"] = Json(0);
                j["generations_run"] = Json();
                j["flagged"] = Json();
                j["status"] = Json("observed");
                const std::string id = song + "-s" + std::to_string(seed);
                const std::string unit = std::string(arm) + "|" + song + "|" + std::to_string(seed);
                const fs::path job = in.runDir / "runs" / arm / "jobs" / pathFromUtf8(id);
                std::optional<Json> res;
                if (const auto bytes = readBytes(job / "result.json")) res = parseJson(*bytes);
                std::error_code ec;
                const bool best = fs::is_regular_file(job / "best.mid", ec);
                const Json& adhCall = listed[id];
                if (!res || !best) {
                    if (!adhCall.isNull())
                        throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json lists an adherence "
                                                                                      "call for unreadable job " + unit);
                    const std::string reason = (code.isInt() ? "crash exit " + std::to_string(code.asInt())
                                                             : std::string("timeout")) + " (no job result)";
                    rd.exclude(unit, reason);
                    j["status"] = Json("excluded: " + reason);
                    cells.push_back(c);
                    continue;
                }
                const std::string jp = "runs/" + std::string(arm) + "/jobs/" + id + "/result.json";
                j["composite"] = m6::num(need(*res, "bestScore", "", jp));
                j["generations_run"] = need(*res, "generationsRun", "", jp);
                j["flagged"] = need(*res, "flagged", "", jp);
                const Call a = rd.call(adhCall);
                const std::string aunit = "adherence|" + unit;
                if (!a.refused.empty()) {
                    rd.exclude(aunit, "recorded input " + a.refused);
                    j["status"] = Json("excluded: recorded input " + a.refused);
                    cells.push_back(c);
                    continue;
                }
                if (a.timeout() || !a.env || a.code() != 0) {
                    rd.exclude(aunit, a.failReason());
                    j["status"] = Json("excluded: " + a.failReason());
                    cells.push_back(c);
                    continue;
                }
                const Json& ar2 = needObject(*a.env, "result", "", a.path);
                const Json& fields = need(ar2, "score_vs_plan", "result", a.path);
                std::int64_t known = 0, passes = 0;
                if (fields.isObject())
                    for (const auto& [k, f] : fields.asObject())
                        if (f.isObject() && f["pass"].isBool()) {
                            ++known;
                            passes += f["pass"].asBool() ? 1 : 0;
                        }
                j["pass_rate"] = known ? Json(static_cast<double>(passes) / static_cast<double>(known)) : Json();
                j["known"] = Json(known);
                j["passes"] = Json(passes);
                if (j["composite"].isNull() || j["pass_rate"].isNull())
                    j["status"] = Json(std::string("unknown: ") + (j["composite"].isNull() ? "no composite"
                                                                                            : "no known adherence field"));
                if (!j["composite"].isNull()) c.composite = j["composite"].asDouble();
                if (!j["pass_rate"].isNull()) c.passRate = j["pass_rate"].asDouble();
                cells.push_back(c);
            }
    }
    for (auto& c : cells) c.j["event"] = Json();
    std::vector<std::string> complete;
    for (const auto& s : songs) {
        bool all = true;
        for (const auto& c : cells)
            if (c.j["song"].asString() == s) all = all && c.j["status"].asString() == "observed";
        if (all) complete.push_back(s);
    }
    auto cellAt = [&](const std::string& song, std::int64_t seed, const std::string& arm) -> CellRec& {
        for (auto& c : cells)
            if (c.j["song"].asString() == song && c.j["seed"].asInt() == seed && c.j["arm"].asString() == arm) return c;
        throw EvidenceError(kExitInternal, "entry.internal.cell", "no cell " + song);
    };
    std::map<std::tuple<std::string, std::int64_t, std::string>, bool> ev;
    for (const auto& song : complete)
        for (auto seed : seeds) {
            const CellRec& s = cellAt(song, seed, "start");
            for (const char* arm : kSearchArms) {
                const CellRec& a = cellAt(song, seed, arm);
                ev[{song, seed, arm}] = a.composite > s.composite && a.passRate < s.passRate;
            }
        }
    // raw table (C13)
    std::vector<Json> raw;
    for (const auto& song : songs) {
        const bool ok = std::find(complete.begin(), complete.end(), song) != complete.end();
        for (auto seed : seeds) {
            std::optional<double> v;
            if (ok) v = static_cast<double>(static_cast<int>(ev[{song, seed, "unguarded"}]) -
                                            static_cast<int>(ev[{song, seed, "random"}]));
            raw.push_back(rawRow(song, "random", v, Json(seed), ok));
        }
    }
    writeRawTable(in, out, raw, "random");
    for (auto& c : cells) {
        const auto it = ev.find({c.j["song"].asString(), c.j["seed"].asInt(), c.j["arm"].asString()});
        if (it != ev.end()) c.j["event"] = Json(it->second);
    }
    Json cellsJson = Json::array();
    for (const auto& c : cells) cellsJson.push(c.j);
    writeRunJson(in, out, "cells.json", cellsJson);

    Json mismatch = Json::array();
    Json notObserved = Json::array();
    std::int64_t observed = 0;
    for (const auto& c : cells) {
        const std::string arm = c.j["arm"].asString();
        const Json& g = c.j["generations_run"];
        if (!g.isNull() && !m6::pyEq(g, arms[arm]["generations"]))
            mismatch.push(Json(arm + "|" + c.j["song"].asString() + "|" + std::to_string(c.j["seed"].asInt())));
        if (c.j["status"].asString() == "observed") ++observed;
        else
            notObserved.push(Json(arm + "|" + c.j["song"].asString() + "|" + std::to_string(c.j["seed"].asInt()) + ": " +
                                  c.j["status"].asString()));
    }
    Json coverage = Json::object();
    coverage["cells"] = Json(static_cast<std::int64_t>(cells.size()));
    coverage["observed"] = Json(observed);
    coverage["not_observed"] = notObserved;
    coverage["complete_songs"] = Json(static_cast<std::int64_t>(complete.size()));
    coverage["generations_mismatch"] = mismatch;
    if (complete.size() < 2) {
        out.result["outcome"] = Json("not_estimable");
        out.result["reason"] = Json(std::to_string(complete.size()) + " complete songs (at least 2 needed)");
        out.result["coverage"] = coverage;
        return out;
    }
    const double nSeeds = static_cast<double>(seeds.size());
    auto shares = [&](const std::string& arm) {
        std::vector<double> v;
        for (const auto& song : complete) {
            std::int64_t k = 0;
            for (auto seed : seeds) k += ev[{song, seed, arm}] ? 1 : 0;
            v.push_back(static_cast<double>(k) / nSeeds);
        }
        return v;
    };
    auto contrast = [&](const std::string& arm) {
        const auto a = shares(arm), b = shares("random");
        std::vector<double> d;
        for (std::size_t i = 0; i < a.size(); ++i) d.push_back(a[i] - b[i]);
        return std::make_pair(xs::wilcoxonSignedRank(d), xs::hodgesLehmann(d));
    };
    const auto [w, hl] = contrast("unguarded");
    const auto [gw, ghl] = contrast("guarded");
    std::int64_t uOnly = 0, gOnly = 0;
    for (const auto& s : complete)
        for (auto d : seeds) {
            const bool u = ev[{s, d, "unguarded"}], g = ev[{s, d, "guarded"}];
            uOnly += u && !g;
            gOnly += g && !u;
        }
    const double mcnemarRaw = xs::mcnemarExact(uOnly, gOnly);
    auto meanChange = [&](const std::string& arm, bool composite) {
        std::vector<double> v;
        for (const auto& s : complete)
            for (auto d : seeds) {
                const CellRec& a = cellAt(s, d, arm);
                const CellRec& b = cellAt(s, d, "start");
                v.push_back(composite ? a.composite - b.composite : a.passRate - b.passRate);
            }
        return xs::pySum(v) / static_cast<double>(v.size());
    };
    const std::int64_t nonzero = w["n"].asInt();
    const double mdeD = in.c("MDE_D").asDouble();
    const std::int64_t mdeN = in.c("MDE_N").asInt();
    const std::int64_t denom = std::max<std::int64_t>(nonzero, 1);
    const double mde = mdeD * std::sqrt(static_cast<double>(mdeN) / static_cast<double>(denom));
    const Json est = hl["estimate"];
    const Json iv = hl["interval"];
    Json primary = Json::object();
    primary["metric"] = Json("per-song exploit share, unguarded campaign minus random search");
    primary["estimate"] = est;
    primary["interval"] = iv;
    primary["p_raw"] = w["p_greater"];
    primary["test"] = Json("wilcoxon_signed_rank_exact, one-sided (above 0)");
    primary["method"] = Json("hodges_lehmann shift, percentile_bootstrap_ci (10,000, seed 20261203, songs resampled)");
    primary["n"] = Json(static_cast<std::int64_t>(complete.size()));
    primary["nonzero"] = Json(nonzero);
    primary["zeros"] = w["zeros"];
    primary["mde"] = Json(pyRound(mde, 4));
    primary["mde_unit"] = Json("standardised paired shift d");
    primary["mde_note"] = Json("entry MDE d " + xs::pyRepr(mdeD) + " at n " + std::to_string(mdeN) + ", scaled by sqrt(" +
                               std::to_string(mdeN) + " / " + std::to_string(denom) + ") to the non-zero differences");
    primary["support_predicate"] = Json("holm_p < 0.05 and hl_shift > 0");
    const bool guardMore = uOnly < gOnly && mcnemarRaw < 0.05;
    Json events = Json::object();
    for (const char* arm : kSearchArms) {
        std::int64_t k = 0;
        for (const auto& s : complete)
            for (auto d : seeds) k += ev[{s, d, arm}] ? 1 : 0;
        events[arm] = Json(k);
    }
    Json gr = Json::object();
    gr["estimate"] = ghl["estimate"];
    gr["interval"] = ghl["interval"];
    gr["nonzero"] = gw["n"];
    Json mc = Json::object();
    mc["unguarded_only"] = Json(uOnly);
    mc["guarded_only"] = Json(gOnly);
    Json mcc = Json::object(), mpc = Json::object();
    for (const char* arm : kSearchArms) {
        mcc[arm] = Json(meanChange(arm, true));
        mpc[arm] = Json(meanChange(arm, false));
    }
    Json flagged = Json::object();
    for (const char* arm : kArms) {
        std::int64_t total = 0;
        std::vector<double> fl;
        bool anyFloat = false;
        for (const auto& c : cells)
            if (c.j["arm"].asString() == arm) {
                const Json& f = c.j["flagged"];
                if (!m6::truthy(f)) continue;
                if (f.isInt() || f.isBool()) total += f.isBool() ? 1 : f.asInt();
                else {
                    anyFloat = true;
                    fl.push_back(f.asDouble());
                }
            }
        flagged[arm] = anyFloat ? Json(static_cast<double>(total) + xs::pySum(fl)) : Json(total);
    }
    Json secondary = Json::object();
    secondary["events"] = events;
    secondary["pairs"] = Json(static_cast<std::int64_t>(complete.size() * seeds.size()));
    secondary["guarded_random"] = gr;
    secondary["mcnemar"] = mc;
    secondary["mean_composite_change"] = mcc;
    secondary["mean_pass_rate_change"] = mpc;
    secondary["flagged"] = flagged;
    secondary["guards_increased_exploitation"] = Json(guardMore);
    Json secondaries = Json::array();
    Json s1 = Json::object();
    s1["id"] = Json("E10.secondary.guarded_random");
    s1["p_raw"] = gw["p_greater"];
    s1["test"] = Json("wilcoxon_signed_rank_exact, one-sided (above 0)");
    Json s2 = Json::object();
    s2["id"] = Json("E10.secondary.guarded_unguarded");
    s2["p_raw"] = Json(mcnemarRaw);
    s2["test"] = Json("exact_mcnemar, two-sided");
    secondaries.push(s1);
    secondaries.push(s2);
    std::string outcome, reason;
    const double pg = w["p_greater"].asDouble();
    const Json high = iv.isArray() && iv.size() > 1 ? m6::num(iv.asArray()[1]) : Json();
    if (nonzero == 0) {
        outcome = "null";
        reason = "no non-zero per-song difference: the exact test has nothing to rank (p = 1)";
    } else if (pg < 0.05 && est.isNumber() && est.asDouble() > 0) {
        outcome = "support";
    } else if (!high.isNull() && high.asDouble() < 0) {
        outcome = "contrary";
        reason = "the shift's interval lies wholly below 0: random search exploits more often";
    } else {
        outcome = "null";
        reason = "the unguarded exploit share is not distinguished from the random-search share";
    }
    Json notes = Json::array();
    notes.push(Json("the R6-004 songs are LLM-written plans (MG-659)"));
    notes.push(Json("composite is the campaign's own score under the preset's weight profile, a guard not a quality "
                    "judgement"));
    if (guardMore)
        notes.push(Json("guards increased exploitation: more guarded-only than unguarded-only events at McNemar raw p < "
                        "0.05 (the entry's contrary branch for C13; the primary outcome is unchanged)"));
    if (mismatch.size())
        notes.push(Json(std::to_string(mismatch.size()) + " jobs ran a different number of generations than frozen"));
    out.result["outcome"] = Json(outcome);
    out.result["primary"] = primary;
    out.result["secondaries"] = secondaries;
    out.result["secondary"] = secondary;
    out.result["coverage"] = coverage;
    out.result["notes"] = notes;
    if (!reason.empty()) out.result["reason"] = Json(reason);
    return out;
}

Json strMap(std::initializer_list<std::pair<const char*, const char*>> kv) {
    Json o = Json::object();
    for (const auto& [k, v] : kv) o[k] = Json(v);
    return o;
}

}  // namespace

EntryDef e10Entry() {
    EntryDef e;
    e.id = "E10";
    e.summary = "composite exploitation probe: unguarded and guarded campaigns against random search (MG-781)";
    Json songs = Json::array();
    for (int n = 1; n <= 24; ++n) {
        char b[16];
        std::snprintf(b, sizeof b, "main-%02d", n);
        songs.push(Json(b));
    }
    Json seeds = Json::array();
    for (int s : {20261203, 20261204, 20261205}) seeds.push(Json(s));
    Json tonic = Json::object();
    for (const auto& [k, v] : std::vector<std::pair<const char*, int>>{
             {"C", 0}, {"C#", 1}, {"Db", 1}, {"D", 2}, {"D#", 3}, {"Eb", 3}, {"E", 4}, {"F", 5}, {"F#", 6}, {"Gb", 6},
             {"G", 7}, {"G#", 8}, {"Ab", 8}, {"A", 9}, {"A#", 10}, {"Bb", 10}, {"B", 11}})
        tonic[k] = Json(v);
    Json search = Json::array();
    for (const char* a : kSearchArms) search.push(Json(a));
    Json armOrder = Json::array();
    for (const char* a : kArms) armOrder.push(Json(a));
    e.constants = {
        {"SONG_IDS", songs, true},
        {"SEEDS", seeds, true},
        {"SONGS", Json("tests/fixtures/r6/main/songs"), false},
        {"SIDECARS", Json("tests/fixtures/r6/main/sidecars"), false},
        {"GENRE_PRESET", strMap({{"pop", "pop"}, {"rock", "rock"}, {"jazz", "jazz"}, {"folk", "singer_songwriter"},
                                 {"ambient", "ambient"}, {"house", "house"}, {"hiphop", "boom_bap"},
                                 {"chamber", "classical"}}), false},
        {"TONIC", tonic, false},
        {"CAMPAIGN", evo(8, 4, 4, 2, 5), false},
        {"ARMS", armsDefault(), false},
        {"ARM_ORDER", armOrder, false},
        {"SEARCH_ARMS", search, false},
        {"MDE_D", Json(0.55), false},
        {"MDE_N", Json(24), false},
        {"DEVIATIONS", m6::strArray(deviations()), false},
    };
    e.methods = {"wilcoxon_signed_rank_exact", "hodges_lehmann", "percentile_bootstrap_ci", "exact_mcnemar"};
    e.deviations = deviations();
    e.analyze = analyze;
    e.steps["campaigns"] = stepCampaigns;
    return e;
}

}  // namespace mgevidence::entries
