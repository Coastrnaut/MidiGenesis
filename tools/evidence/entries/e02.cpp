// E02 plan ablation suite (MG-783, R6-053; migrated by MG-930, Round 7 M1): the analysis of
// scripts/experiments/e02/analysis.py up to the R7 rewrite, ported literally over recorded studio results.
//
// The step list writes every arm of every plan with `studio mgl ablate` (MG-918: full, flat, looped, no-theme,
// no-register) before anything is realised, then per arm makes the old calls (`reproduce` compile check, `snapshot` per
// seed, `adherence`, `metrics`), scores each S3 realisation with `studio analyze form-score` (MG-920, the notes-only
// segmentation of the old script) and swaps two sections of each S3 full realisation with `studio lab perturb --kind
// swap` (RT-C17-1), listing every call in steps.json. This file reads those recorded results, writes ablations.json,
// realisations.json, the C13 raw table, pairs.json, offtarget.json and redteam.json, and returns the result the old
// script returned: S3 brief-level form adherence full minus flat (exact one-sided Wilcoxon or the sign test under the
// fallback, Hodges-Lehmann shift with a percentile bootstrap interval), THEME and REGISTER secondaries with Holm flags,
// off-target TOST rows, the RT-C15-1 and RT-C17-1 red-team checks and the S1/S2 strata (never pooled).
#include "canonjson.h"
#include "entry.h"
#include "pyjson.h"

#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/analysis/experiment_stats.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <set>

namespace mgevidence::entries {

namespace {

namespace xs = mg::xstats;
using mg::Json;

const std::vector<std::string> kAblations = {"flat", "theme", "register"};
const std::vector<std::string> kArms = {"full", "flat", "theme", "register", "looped"};

std::vector<std::string> deviations() {
    return {
        "E02 method note: the entry names the segmentation script scripts/r6/e02/segment_notes.py; the folder is now "
        "scripts/experiments/ and the segmentation lives in scripts/experiments/e02/analysis.py (the round plan's file).",
        "E02 method note: the entry names `studio reproduce` for realisation; it prints the SMF hash but writes no file, so "
        "realisations come from `studio snapshot` with the same plan and seed; `studio reproduce` is the compile check.",
        "E02 method note: the entry names `studio analyze`; the registry metrics come from `studio metrics` (the same "
        "registry, mean over the arm's seeds).",
    };
}

Json strs(std::initializer_list<const char*> v) {
    Json a = Json::array();
    for (const char* s : v) a.push(Json(s));
    return a;
}

Json pairOf(const char* a, const char* b) { return strs({a, b}); }

std::vector<Constant> constants() {
    Json controls = Json::object();
    controls["flat"] = pairOf("baseline.longform", "baseline.arrangement");
    controls["theme"] = pairOf("baseline.melody", "baseline.longform");
    controls["register"] = pairOf("baseline.arrangement", "baseline.melody");
    Json checks = Json::object();
    Json theme = Json::array();
    theme.push(Json("form.motif_recurrence"));
    theme.push(Json(std::int64_t{-1}));
    Json reg = Json::array();
    reg.push(Json("arrangement.register_collisions"));
    reg.push(Json(std::int64_t{1}));
    checks["theme"] = theme;
    checks["register"] = reg;
    Json strata = Json::object();
    strata["S1"] = pairOf("claude-direct-mgl", "claude-tools");
    strata["S2"] = pairOf("local-llm", "local-llm-tools");
    Json mdePre = Json::object();
    mdePre["family"] = Json(0.55);
    mdePre["round"] = Json(0.83);
    return {
        {"SONGS", Json("tests/fixtures/r6/main/songs"), false},
        {"SIDECARS", Json("tests/fixtures/r6/main/sidecars"), false},
        {"N_SEEDS", Json(std::int64_t{5}), false},
        {"MAX_UNITS", Json(), true},  // every S3 song (a test bounds this)
        {"ABLATIONS", strs({"flat", "theme", "register"}), false},
        {"MARGIN", Json(0.05), false},
        {"CONTROLS", controls, false},
        {"REPETITION", strs({"form.repeated_block_coverage", "form.self_similarity_mean", "form.motif_recurrence"}), false},
        {"CHECKS", checks, false},
        // segmentation parameters, fixed on the genre fixtures before the run (research R1); `analyze form-score` holds
        // the same values (MG-920) and the analysis checks its parameters block against them
        {"HALF_KERNEL", Json(std::int64_t{2}), false},
        {"THRESHOLD_SD", Json(0.0), false},
        {"MIN_BARS", Json(std::int64_t{2}), false},
        {"SAME_LABEL", Json(0.95), false},
        {"STRATA", strata, false},
        {"MDE_BOUND", Json(5.0), false},
        {"RT_C15_1_THRESHOLD", Json(0.6), false},
        {"RT_C17_1_THRESHOLD", Json(0.1), false},
        {"MDE_PREREGISTERED", mdePre, false},
    };
}

// ---------------------------------------------------------------------------------------------------- helpers
const mg::JsonArray& arr(const Json& v) {
    static const mg::JsonArray empty;
    return v.isArray() ? v.asArray() : empty;
}

std::vector<std::string> strList(const Json& a) {
    std::vector<std::string> out;
    for (const auto& x : arr(a)) out.push_back(x.asString());
    return out;
}

// stats `clean`: non-finite floats become null, recursively.
Json clean(const Json& x) {
    if (x.isNumber() && !x.isInt() && !std::isfinite(x.asDouble())) return Json();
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

[[maybe_unused]] Json dbl(double x) { return Json(x); }

Json dblArray(const std::vector<double>& v) {
    Json a = Json::array();
    for (double x : v) a.push(Json(x));
    return a;
}

double num(const Json& v) { return v.isBool() ? (v.asBool() ? 1.0 : 0.0) : v.asDouble(); }

bool truthy(const Json& v) {
    if (v.isNull()) return false;
    if (v.isBool()) return v.asBool();
    if (v.isNumber()) return v.asDouble() != 0.0;
    if (v.isString()) return !v.asString().empty();
    if (v.isArray()) return v.size() > 0;
    if (v.isObject()) return !v.asObject().empty();
    return true;
}

// The stats methods the old analysis called, logged as stats.CALLS logs them (MG-706: outermost calls only).
struct StatsLog {
    Json& calls;
    void add(const char* function, const char* method) {
        Json c = Json::object();
        c["function"] = Json(function);
        c["method"] = Json(method);
        calls.push(c);
    }
};

// corpus.PITCH_CLASS and e02 sidecar_attrs: "C major" as key_met attributes ({} when the text does not parse).
Json sidecarAttrs(const Json& keyText) {
    if (!keyText.isString()) return Json::object();
    std::string t = keyText.asString();
    auto isSpace = [](unsigned char ch) { return ch == ' ' || (ch >= 9 && ch <= 13) || ch == 0x1c || ch == 0x1d || ch == 0x1e || ch == 0x1f; };
    std::size_t b = 0, e = t.size();
    while (b < e && isSpace(static_cast<unsigned char>(t[b]))) ++b;
    while (e > b && isSpace(static_cast<unsigned char>(t[e - 1]))) --e;
    t = t.substr(b, e - b);
    static const std::map<char, int> pcs = {{'C', 0}, {'D', 2}, {'E', 4}, {'F', 5}, {'G', 7}, {'A', 9}, {'B', 11}};
    if (t.empty() || !pcs.count(t[0])) return Json::object();
    std::size_t i = 1;
    std::string acc;
    if (i < t.size() && (t[i] == '#' || t[i] == 'b')) acc = t.substr(i++, 1);
    const std::size_t ws = i;
    while (i < t.size() && isSpace(static_cast<unsigned char>(t[i]))) ++i;
    if (i == ws || i >= t.size()) return Json::object();
    std::string mode = t.substr(i);
    for (unsigned char ch : mode)
        if (!(std::isalnum(ch) || ch == '_' || ch >= 0x80)) return Json::object();
    for (char& ch : mode) ch = static_cast<char>(ch >= 'A' && ch <= 'Z' ? ch - 'A' + 'a' : ch);
    const int pc = ((pcs.at(t[0]) + (acc == "#" ? 1 : acc == "b" ? -1 : 0)) % 12 + 12) % 12;
    Json tonic = Json::object();
    tonic["value"] = Json(std::string(1, t[0]) + acc);
    tonic["pc"] = Json(std::int64_t{pc});
    Json m = Json::object();
    m["value"] = Json(mode);
    Json out = Json::object();
    out["key_tonic"] = tonic;
    out["mode"] = m;
    return out;
}

// ---------------------------------------------------------------------------------------------------- recorded calls
struct SeedStep {
    Json seed, snapshot, form, adherence;
    bool fileOk = false;
};

struct Arm {
    std::string arm, status, file;
    Json sha256, ablate, compile, metrics;
    std::int64_t sections = 0;
    std::vector<SeedStep> seeds;
};

struct Unit {
    std::string stratum, unit, group;
    Json target, seeds, attrs;
    std::vector<Arm> arms;
    Json swap;  // {perturb, adherence} or null
};

struct Values {
    Json score, key;
    std::map<std::string, Json> metrics;
    std::int64_t sections = 0;
};
using UnitValues = std::map<std::string, Values>;  // arm -> values (compiled arms only)
using Stratum = std::vector<std::pair<std::string, UnitValues>>;  // (group, values) in unit order

enum class St { Ok, Refused, Excluded };

struct Run {
    const EntryInput& in;
    EntryOutput& out;
    std::string lastPath;

    void exclude(const std::string& unit, const std::string& reason) {
        Json e = Json::object();
        e["unit"] = Json(unit);
        e["reason"] = Json(reason);
        out.exclusions.push(e);
    }

    // e02 `call` + `crashed`: a timeout, exit 1 or a non-zero exit without an envelope is excluded; exit 0 is ok (the
    // old script read `env.get(...)` there, so exit 0 without an envelope raised: exit 5 here); else refused. A refused
    // recorded read is a technical failure and excluded.
    St call(const std::string& unit, const Json& callNo, std::optional<Json>& env) {
        env.reset();
        lastPath = "recorded/call-unknown.json";
        if (!callNo.isInt()) {
            exclude(unit, "recorded input recorded.unlisted");
            out.technicalFailures.push(technicalFailure(lastPath, "recorded.unlisted"));
            return St::Excluded;
        }
        const auto e = in.recorded->envelopeOfCall(callNo.asInt());
        if (!e.refused.empty()) {
            exclude(unit, "recorded input " + e.refused);
            out.technicalFailures.push(technicalFailure(e.path, e.refused));
            return St::Excluded;
        }
        env = e.envelope;
        lastPath = e.path;
        if (!e.exit.isInt()) {
            exclude(unit, "timeout");
            return St::Excluded;
        }
        const auto code = e.exit.asInt();
        if (code == 1 || (code != 0 && !env)) {
            exclude(unit, "crash exit " + std::to_string(code));
            return St::Excluded;
        }
        if (code == 0 && (!env || !env->isObject()))
            throw EvidenceError(kExitValidation, "entry.validation.missing_key",
                                "required key result missing in " + lastPath + " (exit 0 without an envelope)");
        return code == 0 ? St::Ok : St::Refused;
    }

    const Json& result(const std::optional<Json>& env) const { return needObject(*env, "result", "", lastPath); }

    // A step the old script computed in Python (ablation, segmentation, swap) could not fail there; its studio call
    // failing ends the analysis (exit 5), never an exclusion.
    const Json& stepResult(const std::string& what, const Json& callNo) {
        std::optional<Json> env;
        lastPath = "recorded/call-unknown.json";
        if (!callNo.isInt())
            throw EvidenceError(kExitRefused, "entry.refused.recorded.unlisted", what + ": no recorded call listed");
        const auto e = in.recorded->envelopeOfCall(callNo.asInt());
        if (!e.refused.empty())
            throw EvidenceError(kExitRefused, "entry.refused." + e.refused, what + ": " + e.refused + " " + e.path);
        lastPath = e.path;
        if (!e.exit.isInt() || e.exit.asInt() != 0 || !e.envelope)
            throw EvidenceError(kExitValidation, "entry.validation.step_failed",
                                what + " did not succeed (" + dumps(e.exit, Form::Compact) + ") in " + e.path);
        stepEnv = *e.envelope;
        return needObject(stepEnv, "result", "", lastPath);
    }
    Json stepEnv;
};

Json mean(const std::vector<double>& v) { return v.empty() ? Json() : Json(xs::mean(v)); }

// ---------------------------------------------------------------------------------------------------- statistics
struct Paired {
    std::vector<std::string> ids;
    std::vector<double> a, b;
    std::vector<double> diffs() const {
        std::vector<double> d;
        for (std::size_t i = 0; i < a.size(); ++i) d.push_back(a[i] - b[i]);
        return d;
    }
};

using Getter = std::function<std::optional<double>(const Values*)>;

const Values* armOf(const UnitValues& v, const std::string& arm) {
    const auto it = v.find(arm);
    return it == v.end() ? nullptr : &it->second;
}

// `paired`: prompt-level means (group = prompt for S1/S2, the song for S3) of the units with both arms valued.
Paired paired(const Stratum& units, const std::string& ablation, const Getter& get) {
    std::map<std::string, std::vector<std::pair<double, double>>> by;
    for (const auto& [group, vals] : units) {
        const auto a = get(armOf(vals, "full"));
        const auto b = get(armOf(vals, ablation));
        if (a && b) by[group].push_back({*a, *b});
    }
    Paired p;
    for (const auto& [g, xs2] : by) {
        p.ids.push_back(g);
        std::vector<double> x, y;
        for (const auto& [u, w] : xs2) {
            x.push_back(u);
            y.push_back(w);
        }
        p.a.push_back(xs::mean(x));
        p.b.push_back(xs::mean(y));
    }
    return p;
}

std::optional<double> fromJson(const Json& v) {
    if (v.isNull()) return std::nullopt;
    return num(v);
}

Getter scoreOf() {
    return [](const Values* v) { return v ? fromJson(v->score) : std::nullopt; };
}
Getter keyOf() {
    return [](const Values* v) { return v ? fromJson(v->key) : std::nullopt; };
}
Getter metricOf(const std::string& id) {
    return [id](const Values* v) -> std::optional<double> {
        if (!v) return std::nullopt;
        const auto it = v->metrics.find(id);
        return it == v->metrics.end() ? std::nullopt : fromJson(it->second);
    };
}

struct Stats {
    const EntryInput& in;
    StatsLog log;
    std::map<std::int64_t, double> mdeCache;

    // `one_sided`: (p greater, p less, method)
    std::tuple<double, double, std::string> oneSided(const std::vector<double>& d) {
        const bool fallback = in.steps["context"]["fallback_active"].isBool() && in.steps["context"]["fallback_active"].asBool();
        if (fallback) {
            log.add("sign_test", "sign_test");
            const Json t = xs::signTest(d);
            return {t["p_greater"].asDouble(), t["p_less"].asDouble(), "sign_test"};
        }
        log.add("wilcoxon_signed_rank", "wilcoxon_signed_rank_exact");
        const Json t = xs::wilcoxonSignedRank(d);
        return {t["p_greater"].asDouble(), t["p_less"].asDouble(), "wilcoxon_signed_rank_exact"};
    }

    Json shift(const std::vector<double>& d) {
        log.add("hodges_lehmann", "hodges_lehmann");
        const Json hl = xs::hodgesLehmann(d);
        Json s = Json::object();
        for (const char* k : {"estimate", "interval", "method", "zeros"}) s[k] = hl[k];
        return s;
    }

    // `mde_at`: (MDE in d units at power 0.8, note)
    std::pair<double, Json> mdeAt(std::int64_t n) {
        const double bound = in.c("MDE_BOUND").asDouble();
        if (!mdeCache.count(n))
            mdeCache[n] = xs::mde([n](double e) { return xs::powerWilcoxon(n, e)["power"].asDouble(); }, xs::kPowerTarget, 0.0, bound);
        const double v = mdeCache[n];
        if (!std::isnan(v)) return {v, Json()};
        return {bound, Json("power 0.8 not reached for d <= " + xs::pyFormatG(bound) + " at n = " + std::to_string(n) +
                            "; the value is the search bound")};
    }

    Json tostRow(const std::string& field, const std::string& family, const std::vector<double>& d) {
        log.add("tost_paired", "tost");
        const Json t = xs::tostPaired(d, in.c("MARGIN").asDouble());
        Json r = Json::object();
        r["field"] = Json(field);
        r["family"] = Json(family);
        r["n"] = Json(static_cast<std::int64_t>(d.size()));
        r["estimate"] = t["estimate"];
        r["interval90"] = t["interval90"];
        r["equivalent"] = t["equivalent"];
        r["outcome"] = t["outcome"];
        r["raw"] = t;
        return r;
    }

    // `offtarget`: per ablation (in ABLATIONS order) the TOST rows of the realised key and every non-control family
    Json offtarget(const Stratum& units, const std::map<std::string, std::string>& families,
                   std::vector<std::pair<std::string, Json>>& ordered) {
        Json out = Json::object();
        const Json& controls = in.c("CONTROLS");
        std::set<std::string> ids;
        for (const auto& [g, v] : units)
            if (const Values* f = armOf(v, "full"))
                for (const auto& [m, x] : f->metrics) ids.insert(m);
        for (const auto& ab : kAblations) {
            Json rows = Json::array();
            Paired k = paired(units, ab, keyOf());
            if (!k.ids.empty()) rows.push(tostRow("realised_key_met", "key", k.diffs()));
            std::set<std::string> ctl;
            for (const auto& c : arr(controls[ab])) ctl.insert(c.asString());
            for (const auto& mid : ids) {
                const auto fam = families.find(mid);
                if (fam == families.end() || ctl.count(fam->second)) continue;
                Paired p = paired(units, ab, metricOf(mid));
                if (p.ids.size() >= 2) rows.push(tostRow(mid, fam->second, p.diffs()));
            }
            out[ab] = rows;
            ordered.push_back({ab, rows});
        }
        return out;
    }

    Json redTeamLoop(const Stratum& units) {
        Json rows = Json::array();
        std::vector<double> seps;
        bool anyNan = false;
        for (const auto& mid : strList(in.c("REPETITION"))) {
            Paired p = paired(units, "looped", metricOf(mid));
            Json row = Json::object();
            row["metric"] = Json(mid);
            if (p.ids.empty()) {
                row["n"] = Json(std::int64_t{0});
                row["separation"] = Json();
                rows.push(row);
                continue;
            }
            const auto full = p.a, loop = p.b;
            // the units are the (full, looped) pairs: indices into them, as stats resamples list(zip(full, loop))
            std::vector<double> idx;
            for (std::size_t i = 0; i < full.size(); ++i) idx.push_back(static_cast<double>(i));
            const xs::Statistic sep = [&](const std::vector<double>& pick) {
                std::vector<double> x, y;
                for (double i : pick) {
                    x.push_back(full[static_cast<std::size_t>(i)]);
                    y.push_back(loop[static_cast<std::size_t>(i)]);
                }
                const double auc = xs::aucMannWhitney(x, y);
                return auc == auc ? std::max(auc, 1 - auc) : xs::kNaN;
            };
            log.add("percentile_bootstrap_ci", "percentile_bootstrap_ci");
            const Json boot = xs::percentileBootstrapCi(idx, sep, xs::kBootstrapResamples, xs::kBootstrapSeed, 0.95,
                                                        "separation_auc");
            row["n"] = Json(static_cast<std::int64_t>(p.ids.size()));
            row["separation"] = boot["estimate"];
            row["interval"] = boot["interval"];
            rows.push(row);
            const double s = boot["estimate"].isNumber() ? boot["estimate"].asDouble() : xs::kNaN;
            if (std::isnan(s)) anyNan = true;
            seps.push_back(s);
        }
        const double thr = in.c("RT_C15_1_THRESHOLD").asDouble();
        bool all = !anyNan;
        for (double s : seps) all = all && s <= thr;
        Json r = Json::object();
        r["case"] = Json("RT-C15-1");
        r["threshold"] = in.c("RT_C15_1_THRESHOLD");
        r["rows"] = rows;
        r["upheld"] = Json(!seps.empty() && all);
        return r;
    }
};

EntryOutput analyze(const EntryInput& in) {
    EntryOutput out;
    Run run{in, out, {}, {}};
    Json statsCalls = Json::array();
    Stats st{in, StatsLog{statsCalls}, {}};
    const Json& steps = in.steps;

    // ---- units and their ablated plans (`mgl ablate`, recorded before any realisation)
    std::vector<Unit> units;
    Json records = Json::array();
    for (const auto& u : arr(need(steps, "units", "steps", "steps.json"))) {
        Unit x;
        x.stratum = u["stratum"].asString();
        x.unit = u["unit"].asString();
        x.group = u["group"].asString();
        x.target = u["target"];
        x.seeds = u["seeds"];
        x.attrs = u.contains("key_text") ? sidecarAttrs(u["key_text"]) : u["attrs"];
        x.swap = u["swap"];
        for (const auto& a : arr(u["arms"])) {
            Arm arm;
            arm.arm = a["arm"].asString();
            arm.ablate = a["ablate"];
            arm.compile = a["compile"];
            arm.metrics = a["metrics"];
            const std::string what = "mgl ablate " + x.stratum + "/" + x.unit + "." + arm.arm;
            const Json& r = run.stepResult(what, arm.ablate);
            const std::string status = needString(r, "status", "result", run.lastPath).asString();
            arm.sections = need(r, "sections_after", "result", run.lastPath).asInt();
            Json rec = Json::object();
            rec["stratum"] = Json(x.stratum);
            rec["unit"] = Json(x.unit);
            rec["arm"] = Json(arm.arm);
            if (status == "ablated") {
                arm.status = "ablated";
                arm.file = a["file"].asString();
                arm.sha256 = needString(r, "sha256", "result", run.lastPath);
            } else if (status == "not_applicable") {
                arm.status = "not_ablatable";
            } else {
                throw EvidenceError(kExitValidation, "entry.validation.key_type",
                                    "key result.status in " + run.lastPath + " is not ablated or not_applicable");
            }
            for (const auto& s : arr(a["seeds"])) {
                SeedStep ss;
                ss.seed = s["seed"];
                ss.snapshot = s["snapshot"];
                ss.fileOk = s["file_ok"].isBool() && s["file_ok"].asBool();
                ss.form = s["form"];
                ss.adherence = s["adherence"];
                arm.seeds.push_back(ss);
            }
            x.arms.push_back(std::move(arm));
        }
        units.push_back(std::move(x));
    }
    auto recordOf = [](const Unit& u, const Arm& a) {
        Json rec = Json::object();
        rec["stratum"] = Json(u.stratum);
        rec["unit"] = Json(u.unit);
        rec["arm"] = Json(a.arm);
        rec["status"] = Json(a.status);
        rec["file"] = a.file.empty() ? Json() : Json(a.file);
        rec["sha256"] = a.sha256;
        return rec;
    };

    // ---- families of the registry cards (condition 10: the call must succeed; id, family, definition.units required)
    std::map<std::string, std::string> families;
    {
        const Json& cc = need(steps, "cards_call", "steps", "steps.json");
        if (!cc.isInt())
            throw EvidenceError(kExitValidation, "entry.validation.key_type", "steps.cards_call in steps.json is not a call number");
        const auto e = in.recorded->envelopeOfCall(cc.asInt());
        if (!e.refused.empty())
            throw EvidenceError(kExitRefused, "entry.refused." + e.refused, "metrics card --all: " + e.refused + " " + e.path);
        if (!e.exit.isInt() || e.exit.asInt() != 0)
            throw EvidenceError(kExitValidation, "entry.validation.cards_failed",
                                "metrics card --all did not succeed (" + dumps(e.exit, Form::Compact) + ") in " + e.path);
        if (!e.envelope)
            throw EvidenceError(kExitValidation, "entry.validation.missing_key", "required key result missing in " + e.path);
        const Json& res = needObject(*e.envelope, "result", "", e.path);
        for (const auto& card : needArray(res, "cards", "result", e.path).asArray()) {
            const std::string id = needString(card, "id", "result.cards[]", e.path).asString();
            const Json& fam = need(card, "family", "result.cards[" + id + "]", e.path);
            const Json& def = needObject(card, "definition", "result.cards[" + id + "]", e.path);
            const Json& unitsText = need(def, "units", "result.cards[" + id + "].definition", e.path);
            const std::string f = fam.isString() ? fam.asString() : xs::pyStr(fam);
            const std::string us = unitsText.isString() ? unitsText.asString() : xs::pyStr(unitsText);
            if (f.rfind("baseline.", 0) == 0 && us.rfind("ratio 0..1", 0) == 0) families[id] = f;
        }
    }

    // ---- per unit and arm: compile, realise per seed (form score, adherence), metrics
    Json rows = Json::array();
    std::map<std::string, Stratum> done;
    std::vector<std::string> strataOrder;
    std::map<std::string, bool> fullScored;  // unit -> the first seed's full realisation scored (u["full_mid"])
    for (auto& u : units) {
        UnitValues values;
        const auto seedsList = arr(u.seeds);
        for (auto& a : u.arms) {
            if (a.status != "ablated") continue;
            std::optional<Json> env;
            const St c = run.call(u.unit + "/" + a.arm + "/compile", a.compile, env);
            if (c != St::Ok) {
                a.status = c == St::Refused ? "uncompilable" : "excluded";
                continue;
            }
            std::vector<double> scores, keys;
            for (const auto& s : a.seeds) {
                Json row = Json::object();
                row["stratum"] = Json(u.stratum);
                row["unit"] = Json(u.unit);
                row["arm"] = Json(a.arm);
                row["seed"] = s.seed;
                const std::string tag = u.unit + "/" + a.arm + "/" + xs::pyStr(s.seed);
                const St sn = run.call(tag, s.snapshot, env);
                if (sn != St::Ok || !s.fileOk) {
                    row["status"] = Json(sn == St::Excluded ? "excluded" : "refused");
                    rows.push(row);
                    continue;
                }
                row["status"] = Json("scored");
                if (!u.target.isNull()) {
                    const Json& r = run.stepResult("analyze form-score " + tag, s.form);
                    const std::string& f = run.lastPath;
                    row["boundaries"] = needArray(r, "boundaries", "result", f);
                    const Json& labels = needArray(r, "labels", "result", f);
                    row["labels"] = labels;
                    bool countOk = false, orderOk = false;
                    if (u.target.size() > 0) {
                        const Json& co = need(r, "count_ok", "result", f);
                        const Json& oo = need(r, "order_ok", "result", f);
                        need(r, "score", "result", f);
                        if (!co.isBool() || !oo.isBool())
                            throw EvidenceError(kExitValidation, "entry.validation.key_type",
                                                "count_ok/order_ok in " + f + " are not booleans with --target");
                        countOk = co.asBool();
                        orderOk = oo.asBool();
                    } else {  // an empty brief order: --target - (the old form_score against [])
                        countOk = labels.size() == 0;
                        orderOk = labels.size() == 0;
                    }
                    const double score = (static_cast<double>(countOk) + static_cast<double>(orderOk)) / 2;
                    row["count_ok"] = Json(countOk);
                    row["order_ok"] = Json(orderOk);
                    row["score"] = Json(score);
                    scores.push_back(score);
                }
                const St ad = run.call(tag + "/adherence", s.adherence, env);
                if (ad == St::Ok) {
                    const std::string f = run.lastPath;
                    const Json& res = run.result(env);
                    const Json& svp = needObject(res, "score_vs_plan", "result", f);
                    const Json& rk = need(needObject(res, "realised_key", "result", f), "key", "result.realised_key", f);
                    row["realised_key"] = rk;
                    auto met = mg::analysis::attributeKeyMet(rk, u.attrs);
                    if (!met)
                        throw EvidenceError(kExitValidation, "entry.validation.key_mode",
                                            "key_met of " + tag + ": " + met.error().message);
                    const bool tonic = truthy(u.attrs.isObject() ? u.attrs["key_tonic"] : Json());
                    row["key_met"] = !tonic ? Json() : Json(met.value().value_or(false));
                    for (const char* fld : {"tempo", "metre"})
                        row[std::string(fld) + "_pass"] = need(needObject(svp, fld, "result.score_vs_plan", f), "pass",
                                                               std::string("result.score_vs_plan.") + fld, f);
                    row["sections_pass"] = need(needObject(svp, "sections", "result.score_vs_plan", f), "pass",
                                                "result.score_vs_plan.sections", f);
                    if (!row["key_met"].isNull()) keys.push_back(row["key_met"].asBool() ? 1.0 : 0.0);
                }
                if (a.arm == "full" && !seedsList.empty() && s.seed.isInt() && seedsList[0].isInt() &&
                    s.seed.asInt() == seedsList[0].asInt())
                    fullScored[u.unit] = true;
                rows.push(row);
            }
            Values v;
            const St m = run.call(u.unit + "/" + a.arm + "/metrics", a.metrics, env);
            if (m == St::Ok) {
                for (const auto& [k, x] : needObject(run.result(env), "values", "result", run.lastPath).asObject())
                    if (x.isNumber() || x.isBool()) v.metrics[k] = x;
            }
            v.score = mean(scores);
            v.key = mean(keys);
            v.sections = a.sections;
            values[a.arm] = v;
        }
        if (!done.count(u.stratum)) strataOrder.push_back(u.stratum);
        done[u.stratum].push_back({u.group, values});
    }
    for (const auto& u : units)
        for (const auto& a : u.arms) records.push(recordOf(u, a));
    {
        Json abl = Json::object();
        abl["analysis_sha256"] = need(steps, "analysis_sha256", "steps", "steps.json");
        abl["plans"] = records;
        writeRunJson(in, out, "ablations.json", clean(abl));
        writeRunJson(in, out, "realisations.json", clean(rows));
    }

    // ---- C13 raw table: per S3 song and seed, full minus flat form score
    {
        std::vector<Json> raw;
        for (const auto& u : units) {
            if (u.stratum != "S3") continue;
            auto armRows = [&](const std::string& name) {
                SeedValues sv;
                for (const auto& r : rows.asArray())
                    if (r["stratum"].asString() == "S3" && r["unit"].asString() == u.unit && r["arm"].asString() == name &&
                        r["status"].asString() == "scored") {
                        const Json& sc = r["score"];
                        const std::int64_t seed = r["seed"].asInt();
                        bool found = false;
                        for (auto& [k, v] : sv)
                            if (k == seed) {
                                v = sc.isNull() ? std::nullopt : std::optional<double>(sc.asDouble());
                                found = true;
                            }
                        if (!found) sv.push_back({seed, sc.isNull() ? std::nullopt : std::optional<double>(sc.asDouble())});
                    }
                return sv;
            };
            std::vector<std::int64_t> seeds;
            for (const auto& s : arr(u.seeds)) seeds.push_back(s.asInt());
            for (auto& r : rawArmRows(u.unit, "flat", seeds, armRows("full"), armRows("flat"))) raw.push_back(r);
        }
        writeRawTable(in, out, raw, "flat");
    }

    // ---- red team: RT-C15-1 (looped control separation) and RT-C17-1 (section swap)
    const Stratum s3 = done.count("S3") ? done["S3"] : Stratum{};
    Json red = Json::object();
    red["RT-C15-1"] = st.redTeamLoop(s3);
    {
        std::int64_t passes = 0, swapped = 0;
        Json notSwappable = Json::array();
        for (const auto& u : units) {
            if (u.stratum != "S3") continue;
            const Json& sw = u.swap;
            if (!fullScored.count(u.unit) || !sw.isObject() || sw["perturb"].isNull()) {
                notSwappable.push(Json(u.unit));
                continue;
            }
            const Json& r = run.stepResult("lab perturb --kind swap " + u.unit, sw["perturb"]);
            const std::string status = needString(r, "status", "result", run.lastPath).asString();
            if (status != "perturbed") {
                notSwappable.push(Json(u.unit));
                continue;
            }
            std::optional<Json> env;
            if (run.call(u.unit + "/swap", sw["adherence"], env) != St::Ok) {
                notSwappable.push(Json(u.unit));
                continue;
            }
            const std::string f = run.lastPath;
            ++swapped;
            const Json& pass = need(needObject(needObject(run.result(env), "score_vs_plan", "result", f), "sections",
                                               "result.score_vs_plan", f),
                                    "pass", "result.score_vs_plan.sections", f);
            passes += pass.isBool() && pass.asBool();
        }
        const double thr = in.c("RT_C17_1_THRESHOLD").asDouble();
        Json r = Json::object();
        r["case"] = Json("RT-C17-1");
        r["threshold"] = in.c("RT_C17_1_THRESHOLD");
        r["swapped"] = Json(swapped);
        r["passed"] = Json(passes);
        r["rate"] = swapped ? Json(static_cast<double>(passes) / static_cast<double>(swapped)) : Json();
        r["not_swappable"] = notSwappable;
        r["upheld"] = Json(swapped && static_cast<double>(passes) / static_cast<double>(swapped) > thr);
        red["RT-C17-1"] = r;
    }

    // ---- summarise
    Json pairs = Json::object();
    std::map<std::string, Paired> results;
    for (const auto& ab : kAblations) {
        Paired p = paired(s3, ab, scoreOf());
        Json e = Json::object();
        Json ids = Json::array();
        for (const auto& g : p.ids) ids.push(Json(g));
        e["units"] = ids;
        e["full"] = dblArray(p.a);
        e["ablated"] = dblArray(p.b);
        e["diffs"] = dblArray(p.diffs());
        pairs["S3." + ab] = e;
        results[ab] = p;
    }
    std::vector<std::pair<std::string, std::vector<std::pair<std::string, Json>>>> offOrdered;  // insertion order
    Json off = Json::object();
    {
        std::vector<std::pair<std::string, Json>> o;
        off["S3"] = st.offtarget(s3, families, o);
        offOrdered.push_back({"S3", o});
    }
    Json strata = Json::object();
    const Json& absent = steps["absent"];
    for (const char* s : {"S1", "S2"}) {
        Json e = Json::object();
        if (!absent.isNull()) {
            e["status"] = Json("not_estimable");
            e["reason"] = Json("recorded MG-286 sources absent");
            e["coverage"] = absent;
        } else if (!done.count(s) || done[s].empty()) {
            e["status"] = Json("not_estimable");
            e["reason"] = Json("no accepted plan");
            e["coverage"] = Json::array();
        } else {
            std::vector<std::pair<std::string, Json>> o;
            off[s] = st.offtarget(done[s], families, o);
            offOrdered.push_back({s, o});
            std::set<std::string> groups;
            for (const auto& [g, v] : done[s]) groups.insert(g);
            e["status"] = Json("estimated");
            e["units"] = Json(static_cast<std::int64_t>(groups.size()));
        }
        strata[s] = e;
    }
    Json checks = Json::object();
    {
        std::set<std::int64_t> secs;
        for (const auto& [g, v] : s3)
            if (const Values* f = armOf(v, "flat")) secs.insert(f->sections);
        Json a = Json::array();
        for (auto x : secs) a.push(Json(x));
        checks["flat_declared_sections"] = a;
        Json tm = Json::object();
        for (const auto& r : rows.asArray()) {
            if (r["status"].asString() != "scored" || !r.contains("tempo_pass") || r["tempo_pass"].isNull()) continue;
            const std::string key = r["stratum"].asString() + "." + r["arm"].asString();
            Json c = tm.contains(key) ? Json(tm[key]) : Json::object();
            if (!c.contains("realisations")) {
                c["realisations"] = Json(std::int64_t{0});
                c["tempo_pass"] = Json(std::int64_t{0});
                c["metre_pass"] = Json(std::int64_t{0});
            }
            const Json& tp = r["tempo_pass"];
            const Json& mp = r["metre_pass"];
            c["realisations"] = Json(c["realisations"].asInt() + 1);
            c["tempo_pass"] = Json(c["tempo_pass"].asInt() + (tp.isBool() && tp.asBool() ? 1 : 0));
            c["metre_pass"] = Json(c["metre_pass"].asInt() + (mp.isBool() && mp.asBool() ? 1 : 0));
            tm[key] = c;
        }
        checks["tempo_metre"] = tm;
        for (const char* ab : {"theme", "register"}) {
            const Json& ck = in.c("CHECKS")[ab];
            const std::string mid = ck.asArray()[0].asString();
            const double sign = ck.asArray()[1].asDouble();
            Paired p = paired(s3, ab, metricOf(mid));
            std::int64_t moved = 0;
            for (std::size_t i = 0; i < p.a.size(); ++i) moved += (p.b[i] - p.a[i]) * sign > 0;
            Json c = Json::object();
            c["metric"] = Json(mid);
            c["units"] = Json(static_cast<std::int64_t>(p.ids.size()));
            c["moved_as_expected"] = Json(moved);
            checks[ab] = c;
        }
    }
    Json seam = Json::object();
    for (const auto& ab : kAblations) {
        std::set<std::string> mids;
        for (const auto& [g, v] : s3)
            if (const Values* f = armOf(v, "full"))
                for (const auto& [m, x] : f->metrics)
                    if (m.rfind("seam.", 0) == 0) mids.insert(m);
        for (const auto& mid : mids) {
            Paired p = paired(s3, ab, metricOf(mid));
            if (p.ids.empty()) continue;
            Json e = Json::object();
            e["n"] = Json(static_cast<std::int64_t>(p.ids.size()));
            e["mean_difference"] = Json(xs::mean(p.diffs()));
            if (!seam.contains(ab)) seam[ab] = Json::object();
            seam[ab][mid] = e;
        }
    }
    Json effects = Json::array();
    for (const auto& [s, by] : offOrdered)
        for (const auto& [ab, rs] : by)
            for (const auto& r : rs.asArray())
                if (!truthy(r["equivalent"])) effects.push(Json(s + "." + ab + ": " + r["field"].asString()));
    writeRunJson(in, out, "pairs.json", clean(pairs));
    writeRunJson(in, out, "offtarget.json", clean(off));
    writeRunJson(in, out, "redteam.json", clean(red));

    Json secondaries = Json::array();
    for (const char* ab : {"theme", "register"}) {
        const auto d = results[ab].diffs();
        if (d.empty()) continue;
        const auto [p, pl, method] = st.oneSided(d);
        (void)pl;
        const Json sh = st.shift(d);
        Json s = Json::object();
        s["id"] = Json(std::string("E02.") + ab);
        s["n_units"] = Json(static_cast<std::int64_t>(d.size()));
        s["method"] = Json(method);
        s["p_raw"] = Json(p);
        s["estimate"] = sh["estimate"];
        s["interval"] = sh["interval"];
        s["interval_method"] = sh["method"];
        s["zeros"] = sh["zeros"];
        secondaries.push(s);
    }
    if (secondaries.size() > 0) {
        std::vector<xs::PCell> cells;
        for (const auto& s : secondaries.asArray()) cells.push_back({s["id"], s["p_raw"].asDouble()});
        st.log.add("holm", "holm");
        const Json flags = xs::holm(cells);
        Json out2 = Json::array();
        for (std::size_t i = 0; i < secondaries.size(); ++i) {
            Json s = secondaries.asArray()[i];
            s["step_down_rejected"] = flags.asArray()[i]["rejected"];
            out2.push(s);
        }
        secondaries = out2;
    }
    Json offNoRaw = Json::object();
    for (const auto& [s, by] : off.asObject()) {
        Json b = Json::object();
        for (const auto& [ab, rs] : by.asObject()) {
            Json l = Json::array();
            for (const auto& r : rs.asArray()) {
                Json c = Json::object();
                for (const auto& [k, v] : r.asObject())
                    if (k != "raw") c[k] = v;
                l.push(c);
            }
            b[ab] = l;
        }
        offNoRaw[s] = b;
    }
    Json counts = Json::object();
    Json uncompilable = Json::array();
    for (const auto& r : records.asArray()) {
        const std::string key = r["stratum"].asString() + "." + r["arm"].asString();
        const std::string status = r["status"].asString();
        Json c = counts.contains(key) ? Json(counts[key]) : Json::object();
        c[status] = Json((c.contains(status) ? c[status].asInt() : 0) + 1);
        counts[key] = c;
        if (status == "uncompilable")
            uncompilable.push(Json(r["stratum"].asString() + "." + r["unit"].asString() + "." + r["arm"].asString()));
    }
    Json secondary = Json::object();
    secondary["offtarget"] = offNoRaw;
    secondary["offtarget_effects"] = effects;
    secondary["checks"] = checks;
    secondary["seam"] = seam;
    secondary["strata"] = strata;
    secondary["redteam"] = red;
    secondary["ablation_counts"] = counts;
    secondary["excluded"] = needArray(steps, "excluded", "steps", "steps.json");
    secondary["uncompilable"] = uncompilable;
    const auto d = results["flat"].diffs();
    Json coverage = Json::array();
    {
        Json c = Json::object();
        c["stratum"] = Json("S3");
        c["units"] = Json(static_cast<std::int64_t>(s3.size()));
        c["paired"] = Json(static_cast<std::int64_t>(d.size()));
        coverage.push(c);
        for (const char* s : {"S1", "S2"}) {
            Json r = Json::object();
            r["stratum"] = Json(s);
            for (const auto& [k, v] : strata[s].asObject()) r[k] = v;
            coverage.push(r);
        }
    }
    Json res = Json::object();
    if (d.empty()) {
        res["outcome"] = Json("not_estimable");
        res["reason"] = Json("no S3 full/flat pair left");
        res["coverage"] = coverage;
        res["secondary"] = secondary;
    } else {
        const auto [p, pLess, method] = st.oneSided(d);
        const Json sh = st.shift(d);
        const auto n = static_cast<std::int64_t>(d.size());
        const auto mdeV = st.mdeAt(n);
        Json primary = Json::object();
        primary["metric"] = Json("S3 brief-level form adherence (notes-only segmentation), full minus flat");
        primary["stratum"] = Json("S3");
        primary["estimate"] = sh["estimate"];
        primary["interval"] = sh["interval"];
        primary["p_raw"] = Json(p);
        primary["method"] = Json(method);
        primary["interval_method"] = sh["method"];
        primary["mean_difference"] = Json(xs::mean(d));
        primary["n_units"] = Json(n);
        primary["zeros"] = sh["zeros"];
        primary["mde"] = Json(mdeV.first);
        primary["mde_note"] = mdeV.second;
        primary["mde_preregistered"] = in.c("MDE_PREREGISTERED");
        primary["mde_unit"] = Json("standardised paired effect d");
        const double est = sh["estimate"].isNumber() ? sh["estimate"].asDouble() : xs::kNaN;
        std::string outcome = "null";
        Json reason;
        if (p < 0.05 && est > 0) {
            outcome = "support";
        } else if (pLess < 0.05 && est < 0) {
            outcome = "contrary";
            reason = Json("flat above full: one-sided p (flat above full) = " + xs::pyFormatG(pLess, 4));
        }
        res["outcome"] = Json(outcome);
        res["primary"] = primary;
        res["secondaries"] = secondaries;
        res["secondary"] = secondary;
        res["coverage"] = coverage;
        if (!reason.isNull()) res["reason"] = reason;
    }
    out.result = clean(res);
    out.statsCalls = statsCalls;
    return out;
}

}  // namespace

EntryDef e02Entry() {
    EntryDef e;
    e.id = "E02";
    e.summary = "plan ablation suite (MG-783, R6-053; migrated by MG-930)";
    e.constants = constants();
    e.methods = {"wilcoxon_signed_rank_exact", "sign_test", "hodges_lehmann", "percentile_bootstrap", "tost_paired",
                 "auc_mann_whitney", "holm"};
    e.deviations = deviations();
    e.analyze = analyze;
    return e;
}

}  // namespace mgevidence::entries
