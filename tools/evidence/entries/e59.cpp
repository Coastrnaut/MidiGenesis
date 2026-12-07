// E59 trivial-generator controls for the headline metrics (MG-815, R6-223; migrated by MG-934, Round 7 M1): the
// analysis of scripts/experiments/e59/analysis.py up to the R7 rewrite, ported literally over recorded studio results.
//
// The step list realises the 24 R6-004 songs (`studio snapshot`), writes the controls with `studio lab control`
// (MG-919; kinds constant, arpeggio, random for the old generators chord, arpeggio, random), scores every file with
// `studio analyze --all --input` and lists the calls in steps.json. This file reads those recorded results and writes
// controls.json and per-metric.json and returns the result the old script returned: per generator the composite AUC of
// the songs over the controls, a one-sided bootstrap test of AUC <= 0.75 (10,000 resamples, seed 20261203, each sample
// resampled on its own; recorded plans by prompt cluster), the intersection-union outcome and the secondaries. Every
// constant below is the one source (B1); deviations D1-D8 keep the old text.
#include "canonjson.h"
#include "entry.h"
#include "pyjson.h"

#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/core/random.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <optional>
#include <set>

namespace mgevidence::entries {

namespace {

namespace xs = mg::xstats;
using mg::Json;

const char* const kRawNotRepresentable =
    "two-sample composite AUC of the songs over each generator's controls against 0.75 (bootstrap, each "
    "sample resampled on its own), intersection-union over three generators; no paired units";

std::vector<std::string> deviations() {
    return {
        "E59 D1: the entry names scripts/r6/controls/trivial.py; the generators live in scripts/experiments/e59/analysis.py "
        "(lead decision, reversible; owner few-files rule).",
        "E59 D2: the composite is read from the studio analysis result; a build whose `studio analyze` reports none (the "
        "MG-086 composite is printed only by the legacy `midigenesis analyze`, which the runner does not call) ends "
        "not_estimable.",
        "E59 D3: the entry lists no headline metric besides the composite; the research ruling of 2026-12-06 fixes the list "
        "(the composite and 10 manuscript metrics, HEADLINE); a headline metric unknown after the SMF import is reported "
        "not_estimable with its count and stays in the list.",
        "E59 D4: the permutation test of AUC = 0.5 is a two-sample label permutation; the validated permutation_test is a "
        "paired sign-flip test, so that secondary is reported as not computed (the bootstrap AUC intervals carry the same "
        "information; research ruling 2026-12-06).",
        "E59 D7: the composite is never computed by the analysis: without a studio composite on the evidence build the "
        "primary is not_estimable and the secondaries are still reported (research ruling 2026-12-06).",
        "E59 D8: the prompt-cluster counts are the prompts actually present per provider in the R6-220 corpus; the result "
        "names each provider whose count differs from the planned 30.",
        "E59 D5: secondaries carry raw p with ids; Holm within the entry runs in R6-090 (the runner records raw p only).",
        "E59 D6: the entry cites scripts/r6/corpus/loader.py; the R6-220 loader lives at scripts/experiments/corpus.py.",
        "E59 D9: research ruling 2026-12-07 (a runner fix, not a protocol change): the runner calls `studio analyze --all "
        "--composite --input`, so the composite is the MG-895 studio composite, equal to the legacy MG-086 composite "
        "(cli.r6_studio_analyze_composite; research.r7_equiv_e59 on SMF inputs); it is read only from result.composite.score, "
        "and a missing required key of studio output fails the run (not_run with a technical-failure record) instead of "
        "ending not_estimable (MG-934, equivalence condition 10).",
    };
}

Json strs(std::initializer_list<const char*> v) {
    Json a = Json::array();
    for (const char* s : v) a.push(Json(s));
    return a;
}

Json ints(std::initializer_list<std::int64_t> v) {
    Json a = Json::array();
    for (auto x : v) a.push(Json(x));
    return a;
}

std::vector<Constant> constants() {
    Json songs = Json::array();
    for (int n = 1; n <= 24; ++n) {
        char buf[16];
        std::snprintf(buf, sizeof buf, "main-%02d", n);
        songs.push(Json(buf));
    }
    Json kinds = Json::object();
    kinds["chord"] = Json("constant");
    kinds["arpeggio"] = Json("arpeggio");
    kinds["random"] = Json("random");
    return {
        {"SONGS", songs, true},
        {"SONG_DIR", Json("tests/fixtures/r6/main/songs"), false},
        {"SEEDS", ints({20261203, 20261204, 20261205}), true},
        {"GENERATORS", strs({"chord", "arpeggio", "random"}), false},
        {"CONTROL_KIND", kinds, false},  // old generator name -> `studio lab control --kind` (MG-919)
        {"RESAMPLES", Json(std::int64_t{10000}), false},
        {"BOOT_SEED", Json(std::int64_t{20261203}), false},
        {"NULL_AUC", Json(0.75), false},
        {"MDE_AUC", Json(0.90), false},
        {"PPQ", Json(std::int64_t{480}), false},
        {"SCALE", ints({0, 2, 4, 5, 7, 9, 11}), false},
        {"DIRECTED", strs({"conformance", "guard"}), false},
        {"HEADLINE", strs({"harmony.chord_tone_ratio", "melody.stepwise_ratio", "melody.leap_recovery",
                           "melody.motif_recurrence", "melody.interval_entropy", "melody.phrase_development",
                           "rhythm.accent_alignment", "interval.gap_fill", "longform.energy_arc_fit",
                           "tension.curve_correlation"}),
         false},
        {"HEADLINE_SOURCE", Json("research ruling 2026-12-06 (docs/lab/paper/v2/deviation-log.md, E59 (2))"), false},
        {"PLANNED_PROMPTS", Json(std::int64_t{30}), false},
        {"RAW_TABLE_NOT_REPRESENTABLE", Json(kRawNotRepresentable), false},
    };
}

// ------------------------------------------------------------------------------------------------- recorded calls
struct Item {
    std::string set, unit;
    Json cluster, model, song, seed;
    std::string status;
    bool scored = false;               // `values` set (the old dict had the key)
    std::map<std::string, Json> values;
    Json composite;                    // number or null
    std::string path;                  // run-relative path of the realised or written file
};

struct Run {
    const EntryInput& in;
    EntryOutput& out;

    void exclude(const std::string& unit, const std::string& reason) {
        Json e = Json::object();
        e["unit"] = Json(unit);
        e["reason"] = Json(reason);
        out.exclusions.push(e);
    }

    // `failed`: the status of a studio call ("" for exit 0); a crash or timeout is a technical failure (excluded and
    // listed); a refused recorded read is listed as a technical failure and excluded.
    std::string lastPath;  // the recorded file of the last call read (diagnostics)

    std::string failed(const std::string& unit, const Json& call, std::optional<Json>& env) {
        env.reset();
        lastPath = "recorded/call-unknown.json";
        if (!call.isInt()) {
            exclude(unit, "recorded input recorded.unlisted");
            out.technicalFailures.push(technicalFailure("recorded/call-unknown.json", "recorded.unlisted"));
            return "excluded:recorded_input";
        }
        const auto e = in.recorded->envelopeOfCall(call.asInt());
        if (!e.refused.empty()) {
            exclude(unit, "recorded input " + e.refused);
            out.technicalFailures.push(technicalFailure(e.path, e.refused));
            return "excluded:recorded_input";
        }
        env = e.envelope;
        lastPath = e.path;
        if (!e.exit.isInt()) {
            exclude(unit, "timeout");
            return "excluded:timeout";
        }
        const auto code = e.exit.asInt();
        const std::string n = std::to_string(code);
        if (code != 0 && !env) {
            exclude(unit, "crash exit " + n);
            return "excluded:exit " + n;
        }
        return code == 0 ? "" : "refused:exit " + n;
    }

    bool fileThere(const std::string& rel) const {
        std::error_code ec;
        return !rel.empty() && fs::is_regular_file(in.runDir / pathFromUtf8(rel), ec);
    }

    std::string realise(const std::string& unit, const Json& call, const std::string& rel) {
        std::optional<Json> env;
        const std::string s = failed(unit, call, env);
        if (!s.empty()) return s;
        return fileThere(rel) ? "observed" : "no_output";
    }

    // The envelope of an exit-0 call; exit 0 without parseable stdout is a missing `result` (condition 9).
    const Json& envelopeOf(const std::optional<Json>& env, const std::string& what) const {
        if (!env)
            throw EvidenceError(kExitValidation, "entry.validation.missing_key",
                                "required key result missing in " + lastPath + " (" + what + ": exit 0 without an envelope)");
        return *env;
    }

    // `score` (R7 rulings 2026-12-07: `analyze --all --composite --input`, no silent defaults): status, metric values
    // and composite of one SMF through the legacy import. Exit 0 needs result.report.metrics[] with id and value on
    // every row and result.composite.score; a missing key fails the analysis (exit 5), an emitted null is kept.
    void score(Item& it, const Json& call) {
        std::optional<Json> env;
        it.scored = true;
        it.values.clear();
        it.composite = Json();
        const std::string s = failed(it.unit, call, env);
        if (!s.empty()) {
            it.status = s;
            return;
        }
        const std::string what = "analyze of " + it.unit;
        const Json& result = needObject(envelopeOf(env, what), "result", "", lastPath);
        const Json& report = needObject(result, "report", "result", lastPath);
        for (const auto& m : needArray(report, "metrics", "result.report", lastPath).asArray()) {
            const std::string id = needString(m, "id", "result.report.metrics[]", lastPath).asString();
            it.values[id] = need(m, "value", "result.report.metrics[" + id + "]", lastPath);
        }
        const Json& score = need(needObject(result, "composite", "result", lastPath), "score", "result.composite", lastPath);
        it.status = "observed";
        if (score.isNumber()) it.composite = Json(score.asDouble());
        else if (!score.isNull())
            throw EvidenceError(kExitValidation, "entry.validation.key_type",
                                "key result.composite.score in " + lastPath + " is not a number or null");
    }
};

// ------------------------------------------------------------------------------------------------------ statistics
std::vector<double> finite(const std::vector<Json>& v) {
    std::vector<double> out;
    for (const auto& x : v)
        if (x.isNumber() && std::isfinite(x.asDouble())) out.push_back(x.asDouble());
    return out;
}

// `rank_auc`: Mann-Whitney AUC P(a > b) + 0.5 P(tie) by mid-ranks, the old bootstrap's statistic (same float steps).
double rankAuc(const std::vector<double>& a, const std::vector<double>& b) {
    std::vector<std::pair<double, int>> pooled;
    pooled.reserve(a.size() + b.size());
    for (double x : a) pooled.emplace_back(x, 0);
    for (double x : b) pooled.emplace_back(x, 1);
    std::sort(pooled.begin(), pooled.end());
    double rankA = 0.0;
    std::size_t i = 0;
    while (i < pooled.size()) {
        std::size_t j = i;
        while (j < pooled.size() && pooled[j].first == pooled[i].first) ++j;
        const double mid = static_cast<double>(i + j + 1) / 2.0;
        std::int64_t zeros = 0;
        for (std::size_t k = i; k < j; ++k) zeros += pooled[k].second == 0;
        rankA += mid * static_cast<double>(zeros);
        i = j;
    }
    const auto nab = static_cast<std::int64_t>(a.size()) * static_cast<std::int64_t>(b.size());
    return (rankA - static_cast<double>(static_cast<std::int64_t>(a.size()) * static_cast<std::int64_t>(a.size() + 1)) / 2.0) /
           static_cast<double>(nab);
}

std::vector<double> drawn(mg::RandomStream& rng, const std::vector<double>& v) {
    std::vector<double> out;
    for (auto k : xs::drawIndices(rng, v.size())) out.push_back(v[k]);
    return out;
}

struct Stats {
    const EntryInput& in;
    EntryOutput& out;
    std::int64_t resamples() const { return in.c("RESAMPLES").asInt(); }
    std::uint64_t bootSeed() const { return static_cast<std::uint64_t>(in.c("BOOT_SEED").asInt()); }
    double nullAuc() const { return in.c("NULL_AUC").asDouble(); }

    // `separation`: AUC of ref over ctrl; with boot, the 95% percentile interval and the share of resampled AUCs at or
    // below 0.75 (each sample resampled on its own; ref by cluster, then item, when clusters are given).
    Json separation(const std::vector<Json>& refIn, const std::vector<Json>& ctrlIn,
                    const std::optional<std::vector<std::vector<Json>>>& clusters, bool boot) {
        const std::vector<double> ref = finite(refIn), ctrl = finite(ctrlIn);
        const auto unknown = static_cast<std::int64_t>((refIn.size() - ref.size()) + (ctrlIn.size() - ctrl.size()));
        Json row = Json::object();
        row["n_ref"] = Json(static_cast<std::int64_t>(ref.size()));
        row["n_ctrl"] = Json(static_cast<std::int64_t>(ctrl.size()));
        row["n_unknown"] = Json(unknown);
        if (ref.empty() || ctrl.empty()) {
            row["auc"] = Json();
            row["reason"] = Json("no known value in a group");
            return row;
        }
        row["auc"] = Json(pyRound(xs::aucMannWhitney(ref, ctrl), 6));
        if (!boot) return row;
        std::optional<std::vector<std::vector<double>>> cl;
        if (clusters && !clusters->empty()) {
            cl.emplace();
            for (const auto& c : *clusters) {
                auto f = finite(c);
                if (!f.empty()) cl->push_back(std::move(f));
            }
            out.clusterBootstraps.push(Json(static_cast<std::int64_t>(cl->size())));  // MG-721
        }
        mg::RandomStream rng(bootSeed());
        const std::int64_t n = resamples();
        std::vector<double> vals;
        vals.reserve(static_cast<std::size_t>(n));
        std::vector<std::size_t> sizes;
        if (cl)
            for (const auto& c : *cl) sizes.push_back(c.size());
        for (std::int64_t k = 0; k < n; ++k) {
            std::vector<double> r;
            if (cl && !cl->empty()) {
                for (const auto& [ci, ui] : xs::drawClusterUnits(rng, sizes)) r.push_back((*cl)[ci][ui]);
            } else {
                r = drawn(rng, ref);
            }
            vals.push_back(rankAuc(r, drawn(rng, ctrl)));
        }
        Json iv = Json::array();
        iv.push(Json(pyRound(xs::quantile7(vals, 0.025), 6)));
        iv.push(Json(pyRound(xs::quantile7(vals, 0.975), 6)));
        row["interval"] = iv;
        std::int64_t below = 0;
        for (double v : vals) below += v <= nullAuc();
        row["share_at_or_below_null"] = Json(pyRound(static_cast<double>(below) / static_cast<double>(vals.size()), 6));
        row["resamples"] = Json(n);
        row["seed"] = in.c("BOOT_SEED");
        std::string method = "percentile_bootstrap_ci (each sample resampled)";
        if (cl && !cl->empty()) method += "; cluster_bootstrap_ci (" + std::to_string(cl->size()) + " prompt clusters)";
        row["method"] = Json(method);
        return row;
    }
};

struct Table {
    Json rows = Json::array(), summary = Json::object(), comp = Json::object();
};

std::vector<std::string> strList(const Json& a) {
    std::vector<std::string> v;
    for (const auto& x : a.asArray()) v.push_back(x.asString());
    return v;
}

// `table`: per-metric rows of one reference set against each generator, the composite rows and the share summary.
Table table(Stats& st, const std::vector<Item>& refItems, const std::vector<Item>& controls,
            const std::map<std::string, std::string>& dirs, const std::set<std::string>& headline,
            const std::string& setName, bool clustered) {
    std::vector<const Item*> ref;
    for (const auto& i : refItems)
        if (i.status == "observed") ref.push_back(&i);
    std::vector<std::pair<Json, std::vector<const Item*>>> by;  // first-appearance order (a Python dict)
    if (clustered)
        for (const Item* i : ref) {
            auto it = std::find_if(by.begin(), by.end(), [&](const auto& g) { return g.first == i->cluster; });
            if (it == by.end()) {
                by.emplace_back(i->cluster, std::vector<const Item*>{});
                it = by.end() - 1;
            }
            it->second.push_back(i);
        }
    std::set<std::string> names(headline.begin(), headline.end());
    for (const Item* i : ref)
        for (const auto& [m, v] : i->values) names.insert(m);
    for (const auto& i : controls)
        for (const auto& [m, v] : i.values) names.insert(m);
    auto valueOf = [](const Item* i, const std::string& m) {
        const auto it = i->values.find(m);
        return it == i->values.end() ? Json() : it->second;
    };
    Table t;
    const double nullAuc = st.nullAuc();
    for (const auto& gen : strList(st.in.c("GENERATORS"))) {
        std::vector<const Item*> ctrl;
        for (const auto& i : controls)
            if (i.set == gen && i.status == "observed") ctrl.push_back(&i);
        std::int64_t known = 0, sep = 0;
        std::optional<std::vector<std::vector<Json>>> clusters;
        for (const auto& m : names) {
            const auto d = dirs.count(m) ? dirs.at(m) : std::string("none");
            std::vector<Json> rv, cv;
            for (const Item* i : ref) rv.push_back(valueOf(i, m));
            for (const Item* i : ctrl) cv.push_back(valueOf(i, m));
            if (clustered) {
                clusters.emplace();
                for (const auto& [k, grp] : by) {
                    std::vector<Json> c;
                    for (const Item* i : grp) c.push_back(valueOf(i, m));
                    clusters->push_back(std::move(c));
                }
            }
            const bool isHead = headline.count(m) > 0;
            Json row = st.separation(rv, cv, clusters, isHead && d == "higher");
            row["metric"] = Json(m);
            row["direction"] = Json(d);
            row["generator"] = Json(gen);
            row["reference_set"] = Json(setName);
            row["headline"] = Json(isHead);
            const Json auc = row["auc"];
            if (auc.isNull() && isHead) row["status"] = Json("not_estimable");
            if (!auc.isNull()) {
                ++known;
                const double a = auc.asDouble();
                sep += d == "higher" ? (a >= nullAuc) : (std::fabs(a - 0.5) >= 0.25);
                if (d == "higher") row["above_median"] = Json(xs::median(finite(cv)) > xs::median(finite(rv)));
            }
            t.rows.push(row);
        }
        Json notEst = Json::object(), above = Json::array();
        for (const auto& r : t.rows.asArray()) {
            if (r["generator"].asString() != gen) continue;
            if (r["status"].isString() && r["status"].asString() == "not_estimable") notEst[r["metric"].asString()] = r["n_unknown"];
            if (r["above_median"].isBool() && r["above_median"].asBool()) above.push(r["metric"]);
        }
        Json s = Json::object();
        s["metrics_known"] = Json(known);
        s["separating"] = Json(sep);
        s["headline_not_estimable"] = notEst;
        s["registry_share"] = known ? Json(pyRound(static_cast<double>(sep) / static_cast<double>(known), 6)) : Json();
        s["above_median"] = above;
        t.summary[gen] = s;
        if (clustered) {
            clusters.emplace();
            for (const auto& [k, grp] : by) {
                std::vector<Json> c;
                for (const Item* i : grp) c.push_back(i->composite);
                clusters->push_back(std::move(c));
            }
        }
        std::vector<Json> rc, cc;
        for (const Item* i : ref) rc.push_back(i->composite);
        for (const Item* i : ctrl) cc.push_back(i->composite);
        t.comp[gen] = st.separation(rc, cc, clusters, true);
    }
    return t;
}

Json coverageRow(const std::string& set, const std::string& unit, const std::string& status) {
    Json c = Json::object();
    c["set"] = Json(set);
    c["unit"] = Json(unit);
    c["status"] = Json(status);
    return c;
}

const mg::JsonArray& arr(const Json& v) {
    static const mg::JsonArray empty;
    return v.isArray() ? v.asArray() : empty;
}

// ---------------------------------------------------------------------------------------------------------- analysis
EntryOutput analyze(const EntryInput& in) {
    EntryOutput out;
    Run run{in, out};
    Stats st{in, out};
    const Json& steps = in.steps;
    const auto gens = strList(in.c("GENERATORS"));
    Json coverage = Json::array();
    std::vector<Item> items, controls;
    for (const auto& s : arr(steps["items"])) {  // 1. references realised to SMF
        Item it;
        it.set = "songs";
        it.unit = s["unit"].asString();
        it.path = s["path"].asString();
        it.status = run.realise(it.unit, s["calls"]["snapshot"], it.path);
        items.push_back(std::move(it));
    }
    Json listing = Json::array();
    std::vector<const Json*> controlCalls;
    for (const auto& s : arr(steps["controls"])) {  // 2. controls written by `lab control`, listed before any score
        Item c;
        c.set = s["set"].asString();
        c.unit = s["unit"].asString();
        c.song = s["song"];
        c.seed = s["seed"];
        c.status = "no_reference_shape";
        if (s["path"].isString()) {
            c.path = s["path"].asString();
            std::optional<Json> env;
            const std::string f = run.failed(c.unit, s["calls"]["control"], env);
            c.status = !f.empty() ? f : run.fileThere(c.path) ? "written" : "no_output";
            if (c.status == "written") {
                const std::string& f2 = run.lastPath;
                const Json& r = needObject(run.envelopeOf(env, "lab control " + c.unit), "result", "", f2);
                const Json& shp = needObject(r, "shape", "result", f2);
                const Json& tempo = need(shp, "tempo_usec", "result.shape", f2);
                const Json& m = needArray(shp, "metre", "result.shape", f2);
                const Json& q = need(shp, "quarters", "result.shape", f2);
                if (!tempo.isInt() || m.size() != 2 || !m.asArray()[0].isInt() || !m.asArray()[1].isInt() || !q.isNumber())
                    throw EvidenceError(kExitValidation, "entry.validation.key_type",
                                        "result.shape in " + f2 + " is not {tempo_usec: int, metre: [int, int], quarters: number}");
                Json shape = Json::object();
                shape["tempo_usec"] = Json(tempo.asInt());
                Json metre = Json::array();
                for (const auto& x : m.asArray()) metre.push(Json(x.asInt()));
                shape["metre"] = metre;
                shape["quarters"] = Json(q.asDouble());
                Json row = Json::object();
                row["unit"] = Json(c.unit);
                row["kind"] = Json(c.set);
                row["song"] = c.song;
                row["seed"] = c.seed;
                row["shape"] = shape;
                row["sha256"] = needString(r, "sha256", "result", f2);
                listing.push(row);
            }
        }
        controlCalls.push_back(&s);
        controls.push_back(std::move(c));
    }
    Json cdoc = Json::object();
    cdoc["generator_seed_family"] = in.c("BOOT_SEED");
    cdoc["controls"] = listing;
    writeRunJson(in, out, "controls.json", cdoc);

    // `directions`: conformance and guard claim higher (condition 9: the call must succeed and every card has id and
    // kind; the old script read a failed call as no cards, now a failure of the analysis)
    std::map<std::string, std::string> dirs;
    {
        std::set<std::string> directed;
        for (const auto& k : strList(in.c("DIRECTED"))) directed.insert(k);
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
            const Json& kind = need(card, "kind", "result.cards[" + id + "]", e.path);
            dirs[id] = kind.isString() && directed.count(kind.asString()) ? "higher" : "none";
        }
    }
    for (std::size_t k = 0; k < items.size(); ++k) {  // 3. every arm through the same import
        Item& it = items[k];
        if (it.status == "observed") run.score(it, arr(steps["items"])[k]["calls"]["analyze"]);
        coverage.push(coverageRow(it.set, it.unit, it.status));
    }
    for (std::size_t k = 0; k < controls.size(); ++k) {
        Item& c = controls[k];
        if (c.status == "observed" || c.status == "written") run.score(c, (*controlCalls[k])["calls"]["analyze"]);
        coverage.push(coverageRow(c.set, c.unit, c.status));
    }
    std::set<std::string> headline;
    for (const auto& h : strList(in.c("HEADLINE"))) headline.insert(h);
    Table songs = table(st, items, controls, dirs, headline, "songs", false);
    Json rows = songs.rows;

    // recorded plans (R6-220 loader in the step list): never pooled across providers
    const Json& rec = steps["recorded"];
    Json recOut = Json::object();
    if (rec["absent_reason"].isString()) {
        recOut["status"] = Json("not_estimable");
        recOut["reason"] = rec["absent_reason"];
    } else {
        std::map<std::string, std::vector<Item>> sets;
        for (const auto& e : arr(rec["entries"])) {
            if (e["status"].isString()) {  // excluded by the loader (the step list called ctx.exclude)
                coverage.push(coverageRow(e["set"].asString(), e["unit"].asString(), e["status"].asString()));
                continue;
            }
            Item it;
            it.set = e["set"].asString();
            it.unit = e["unit"].asString();
            it.cluster = e["cluster"];
            it.model = e["model"];
            it.path = e["path"].asString();
            it.status = run.realise(it.unit, e["calls"]["snapshot"], it.path);
            if (it.status == "observed") run.score(it, e["calls"]["analyze"]);
            coverage.push(coverageRow(it.set, it.unit, it.status));
            sets[it.set].push_back(std::move(it));
        }
        const auto planned = in.c("PLANNED_PROMPTS").asInt();
        for (const auto& [prov, its] : sets) {
            Table t = table(st, its, controls, dirs, headline, prov, true);
            for (const auto& r : t.rows.asArray()) rows.push(r);
            std::vector<Json> clusters;
            std::int64_t observed = 0;
            for (const auto& i : its) {
                if (std::find(clusters.begin(), clusters.end(), i.cluster) == clusters.end()) clusters.push_back(i.cluster);
                observed += i.status == "observed";
            }
            const auto prompts = static_cast<std::int64_t>(clusters.size());
            Json p = Json::object();
            p["plans"] = Json(static_cast<std::int64_t>(its.size()));
            p["observed"] = Json(observed);
            p["prompts"] = Json(prompts);
            p["planned_prompts"] = Json(planned);
            p["summary"] = t.summary;
            p["composite"] = t.comp;
            if (prompts != planned)
                p["prompts_note"] = Json(prov + ": " + std::to_string(prompts) + " prompt clusters present, not the planned " +
                                         std::to_string(planned));
            recOut[prov] = p;
        }
    }
    Json perMetricSummary = Json::object();
    perMetricSummary["songs"] = songs.summary;
    Json pm = Json::object();
    pm["rows"] = rows;
    pm["summary"] = perMetricSummary;
    pm["recorded"] = recOut;
    writeRunJson(in, out, "per-metric.json", pm);

    Json secondaries = Json::array(), notEst = Json::object();
    for (const auto& r : rows.asArray()) {
        if (r.contains("share_at_or_below_null")) {
            Json s = Json::object();
            s["id"] = Json("E59." + r["reference_set"].asString() + "." + r["generator"].asString() + "." + r["metric"].asString());
            s["metric"] = r["metric"];
            s["generator"] = r["generator"];
            s["reference_set"] = r["reference_set"];
            s["auc"] = r["auc"];
            s["interval"] = r["interval"];
            s["p_raw"] = r["share_at_or_below_null"];
            secondaries.push(s);
        }
        if (r["status"].isString() && r["status"].asString() == "not_estimable")
            notEst[r["metric"].asString()][r["reference_set"].asString() + "/" + r["generator"].asString()] = r["n_unknown"];
    }
    Json headList = Json::array();
    headList.push(Json("composite"));
    for (const auto& h : arr(in.c("HEADLINE"))) headList.push(h);
    Json promptClusters = Json::object(), promptNotes = Json::array();
    for (const auto& [p, v] : recOut.asObject())
        if (v.isObject()) {
            if (v.contains("prompts")) promptClusters[p] = v["prompts"];
            if (v.contains("prompts_note")) promptNotes.push(v["prompts_note"]);
        }
    Json secondary = Json::object();
    secondary["songs"] = songs.summary;
    secondary["recorded"] = recOut;
    secondary["headline"] = headList;
    secondary["headline_source"] = in.c("HEADLINE_SOURCE");
    secondary["headline_not_estimable"] = notEst;
    secondary["prompt_clusters"] = promptClusters;
    secondary["prompt_cluster_notes"] = promptNotes;
    secondary["permutation"] = Json(
        "not_computed: a two-sample label permutation of AUC = 0.5 is not a validated method; "
        "the bootstrap AUC intervals carry the same information (deviation D4)");
    secondary["composite_by_generator"] = songs.comp;

    std::int64_t primaryUnits = 0, bad = 0;
    for (const auto& c : coverage.asArray()) {
        const std::string set = c["set"].asString();
        if (set != "songs" && std::find(gens.begin(), gens.end(), set) == gens.end()) continue;
        ++primaryUnits;
        bad += c["status"].asString() != "observed";
    }
    std::int64_t observedN = 0, noComposite = 0;
    for (const auto* group : {&items, &controls})
        for (const auto& i : *group)
            if (i.status == "observed") {
                ++observedN;
                noComposite += i.composite.isNull();
            }
    Json& res = out.result;
    res["coverage"] = coverage;
    res["secondary"] = secondary;
    res["secondaries"] = secondaries;
    if (bad) {
        res["outcome"] = Json("not_estimable");
        res["reason"] = Json(std::to_string(bad) + " of " + std::to_string(primaryUnits) + " songs and controls not observed");
        return out;
    }
    if (noComposite) {
        res["outcome"] = Json("not_estimable");
        res["reason"] = Json("no composite in the studio analysis of " + std::to_string(noComposite) + " of " +
                             std::to_string(observedN) + " items (`studio analyze` of this build reports none; deviation D2)");
        return out;
    }
    const Json& comp = songs.comp;
    std::string binding = gens.front();
    for (const auto& g : gens)
        if (comp[g]["share_at_or_below_null"].asDouble() > comp[binding]["share_at_or_below_null"].asDouble()) binding = g;
    const double p = comp[binding]["share_at_or_below_null"].asDouble();
    std::vector<std::string> below;
    bool allAbove = true;
    for (const auto& g : gens) {
        if (comp[g]["interval"].asArray()[1].asDouble() < 0.5) below.push_back(g);
        allAbove = allAbove && comp[g]["auc"].asDouble() > in.c("NULL_AUC").asDouble();
    }
    const std::string outcome = !below.empty() ? "contrary" : (p < 0.05 && allAbove) ? "support" : "null";
    Json byGen = Json::object();
    for (const auto& g : gens) {
        Json b = Json::object();
        for (const char* k : {"auc", "interval", "share_at_or_below_null", "n_ref", "n_ctrl"}) b[k] = comp[g][k];
        byGen[g] = b;
    }
    Json primary = Json::object();
    primary["metric"] = Json(
        "composite AUC of the R6-004 songs over each trivial generator (claimed direction: "
        "higher), one-sided bootstrap test of AUC <= 0.75; intersection-union");
    primary["estimate"] = comp[binding]["auc"];
    primary["interval"] = comp[binding]["interval"];
    primary["p_raw"] = comp[binding]["share_at_or_below_null"];
    primary["binding_generator"] = Json(binding);
    primary["mde"] = in.c("MDE_AUC");
    primary["by_generator"] = byGen;
    res["outcome"] = Json(outcome);
    res["primary"] = primary;
    if (outcome == "contrary") {
        std::string list;
        for (const auto& g : below) list += (list.empty() ? "" : ", ") + g;
        res["reason"] = Json("a trivial generator outranks the songs on the composite: " + list);
    } else if (outcome == "null") {
        res["reason"] = Json("composite not shown above 0.75 against " + binding + " (raw p " + pyFloatRepr(p) + ")");
    }
    return out;
}

}  // namespace

EntryDef e59Entry() {
    EntryDef e;
    e.id = "E59";
    e.summary = "trivial-generator controls for the headline metrics (MG-815, R6-223; migrated by MG-934)";
    e.constants = constants();
    e.methods = {"auc_mann_whitney", "percentile_bootstrap_ci (each sample resampled)", "cluster_bootstrap_ci",
                 "permutation_test (not computed, D4)", "holm (R6-090 input)"};
    e.deviations = deviations();
    e.analyze = analyze;
    return e;
}

}  // namespace mgevidence::entries
