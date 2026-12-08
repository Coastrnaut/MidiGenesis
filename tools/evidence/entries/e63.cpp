// E63 parser-only route on held-out phrasings (MG-817, R6-226; migrated by MG-936, Round 7 M2): the analysis of
// scripts/experiments/e63/analysis.py up to the R7 rewrite, ported literally over recorded studio results.
//
// The step list checks the committed held-out hash and the verified holdout (corpus.py), builds the text-stated
// attribute rows of every prompt (input preparation; sealed briefs by id and attributes only), runs P-text (`studio lab
// arm`) and `studio adherence` per prompt with a text attribute and seed, and the E57 seed-2026 check calls, and lists
// them in steps.json. This file judges each realisation against the attributes its own text states (R6-007
// tolerances, corpus.key_met through the MG-923 port), builds the prompt rows, the derangement, the per-attribute
// coverage, the miss classes, the secondaries (Wilcoxon and Hodges-Lehmann of matched minus deranged, per-source
// two-set bootstraps, Holm step-down flags), the E57 check and the primary (held-out minus tuning, two-set percentile
// bootstrap against the margin -0.15, normal-theory MDE), and writes prompts.json and derangement.json.
#include "attributes_common.h"
#include "entry.h"
#include "pyjson.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

namespace mgevidence::entries {

namespace {

namespace xs = mg::xstats;
using mg::Json;
using namespace attr;

const char* const kRawNotRepresentable =
    "difference of the means of two independent prompt sets (held-out minus tuning) against the margin -0.15 "
    "(two-sample bootstrap); no paired units";

std::vector<std::string> deviations() {
    return {
        "E63 method note: the entry names scripts/r6/corpus/holdout_attributes.json; the same R6-220 sidecar lives at "
        "scripts/experiments/holdout_attributes.json (folder renamed 2026-12-05).",
        "E63 method note: the lower side is the percentile bootstrap of the two-set mean difference (prompts resampled "
        "within each set); its one-sided p is (count of resampled differences <= -0.15 + 1) / (resamples + 1). The entry's "
        "fallback is the same bootstrap, so the fallback changes only the method label.",
        "E63 method note: the outcome uses the raw p; Holm within family C01-R3 runs once in the evidence pack.",
        "E63 method note: the E57 equality check runs P-text at seed 2026 on the tuning prompts in addition to the three "
        "primary seeds; it never enters the primary.",
        "E63 method note: the derangement is a fixed function of seed 20261203 and the held-out id order (P031..P040, then "
        "the sealed brief file names of the committed sealed.sha256); derangement.json records it.",
    };
}

Json strs(std::initializer_list<const char*> v) {
    Json a = Json::array();
    for (const char* s : v) a.push(Json(s));
    return a;
}

// NormalDist().inv_cdf(0.95) and inv_cdf(0.80) as CPython 3.12 computes them (statistics._normal_dist_inv_cdf, a pure
// function of its argument): the old mde_for's two constants, written as their exact repr.
constexpr double kZ95 = 1.6448536269514715;
constexpr double kZ80 = 0.8416212335729144;

std::vector<Constant> constants() {
    Json seeds = Json::array();
    for (int s : {20261203, 20261204, 20261205}) seeds.push(Json(s));
    return {
        {"SEEDS", seeds, true},
        {"CHECK_SEED", Json(2026), false},
        {"MARGIN", Json(-0.15), false},
        {"RESAMPLES", Json(xs::kBootstrapResamples), true},
        {"BOOT_SEED", Json(static_cast<std::int64_t>(xs::kBootstrapSeed)), false},
        {"MAX_PROMPTS", Json(), true},
        {"E57_CHECK", Json(true), true},
        {"ATTRS", strs({"key_tonic", "mode", "tempo", "metre"}), false},
        {"E57_RESULT", Json("docs/lab/engineering/rounds/round6/results/E-57/result.json"), false},
        {"E57_STATEMENT", Json("P-text met the stated key at seed 2026"), false},
        {"DERANGEMENT_SEED", Json(20261203), false},  // E57.DERANGEMENT_SEED
        {"NEUTRAL", Json(mg::analysis::kLabNeutralPlan), false},  // E57.NEUTRAL
        {"RAW_TABLE_NOT_REPRESENTABLE", Json(kRawNotRepresentable), false},
    };
}

const std::vector<std::string> kAttrs = {"key_tonic", "mode", "tempo", "metre"};

Json obj(std::initializer_list<std::pair<const char*, Json>> kv) {
    Json o = Json::object();
    for (const auto& [k, v] : kv) o[k] = v;
    return o;
}

// e63 `verdicts(real, ta)`: per text-stated attribute True / False, None otherwise.
Json verdicts(const Json& real, const Json& ta) {
    Json out = Json::object();
    for (const auto& k : kAttrs) out[k] = Json();
    if (ta.contains("tempo")) out["tempo"] = Json(tempoMet(real, ta["tempo"]["value"]));
    if (ta.contains("metre")) out["metre"] = Json(pyEq(real["metre"], ta["metre"]["value"]));
    if (ta.contains("key_tonic")) {
        const Json mode = get(get(ta, "mode"), "value");
        const bool church = truthy(mode) && !(mode.isString() && (mode.asString() == "major" || mode.asString() == "minor" ||
                                                                  mode.asString() == "ionian" || mode.asString() == "aeolian"));
        Json a = Json::object();
        a["key_tonic"] = ta["key_tonic"];
        a["mode"] = church ? obj({{"value", mode}}) : Json();
        out["key_tonic"] = Json(keyMetTrue(real["key"], a));
    }
    if (ta.contains("mode")) out["mode"] = Json(keyMetTrue(real["key"], ta));
    return out;
}

struct Analysis {
    const EntryInput& in;
    EntryOutput& out;

    void exclude(const std::string& unit, const std::string& reason) {
        out.exclusions.push(obj({{"unit", Json(unit)}, {"reason", Json(reason)}}));
    }

    // e63 `realise`: one seed row of a unit from its recorded lab arm and adherence calls.
    Json seedRow(const Json& attrs, const std::string& set, const std::string& id, const Json& s) {
        const std::string uid = set + ":" + id + ":" + std::to_string(s["seed"].asInt());
        Json row = obj({{"seed", s["seed"]}, {"status", Json("ok")}, {"grammar", Json()}, {"defaulted", Json()},
                        {"verdicts", Json()}, {"value", Json()}});
        Json zeros = Json::object();
        for (const auto& k : kAttrs) zeros[k] = attrs.contains(k) ? Json(false) : Json();
        const auto refusedRow = [&](Json& r) {
            r["status"] = Json("refused");
            r["verdicts"] = zeros;
            r["value"] = opt(shareOf(zeros, kAttrs));
        };
        const Call c = readCall(*in.recorded, s["arm_call"]);
        if (c.status == "recorded" || c.status == "crashed") {
            if (c.status == "recorded") {
                exclude(uid, "recorded input " + c.refusedReason);
                out.technicalFailures.push(technicalFailure(c.path, c.refusedReason));
            } else {
                exclude(uid, crashReason(c));
            }
            row["status"] = Json("excluded");
            return row;
        }
        if (c.status == "refused") {  // intention to treat: every stated attribute missed
            refusedRow(row);
            row["exit"] = c.exit;
            return row;
        }
        // lab arm (src/evolution/lab_commands.cpp:215, :239): defaulted and manifest.grammar always emitted
        const Json& res = resultOf(c, "lab arm");
        row["grammar"] = need(needObject(res, "manifest", "result", c.path), "grammar", "result.manifest", c.path);
        const Json& defaulted = needArray(res, "defaulted", "result", c.path);
        row["defaulted"] = defaulted;
        const Call a = readCall(*in.recorded, s["adherence"]);
        if (a.status == "recorded" || a.status == "crashed") {
            if (a.status == "recorded") {
                exclude(uid, "recorded input " + a.refusedReason);
                out.technicalFailures.push(technicalFailure(a.path, a.refusedReason));
            } else {
                exclude(uid, "crash or timeout");
            }
            row["status"] = Json("excluded");
            return row;
        }
        if (a.status == "refused") {
            refusedRow(row);
            return row;
        }
        const Json real = realisedOf(a);
        const Json v = verdicts(real, attrs);
        row["realised"] = real;
        row["verdicts"] = v;
        row["value"] = opt(shareOf(v, kAttrs));
        const auto isFalse = [](const Json& x) { return x.isBool() && !x.asBool(); };
        if (isFalse(v["key_tonic"]) || isFalse(v["mode"])) row["key_miss"] = Json(keyMiss(attrs, real));
        if (isFalse(v["tempo"])) {
            bool announced = false;
            for (const auto& d : defaulted.asArray()) announced = announced || (d.isString() && d.asString() == "tempo");
            row["tempo_miss"] = Json(announced ? "announced_default" : "other");
        }
        return row;
    }
};

std::vector<double> values(const std::vector<const Json*>& rows) {
    std::vector<double> v;
    for (const Json* r : rows)
        if ((*r)["status"].asString() == "ok") v.push_back((*r)["value"].asDouble());
    return v;
}

struct Boot {
    double estimate, lo, hi, lower, p, pZero;
};

// two_set_bootstrap + noninferiority: one RandomStream, held-out then tuning draws per resample.
Boot noninferiority(const std::vector<double>& held, const std::vector<double>& tune, std::int64_t resamples,
                    std::uint64_t seed, double margin) {
    mg::RandomStream rng(seed);
    std::vector<double> diffs;
    diffs.reserve(static_cast<std::size_t>(resamples));
    std::vector<double> h(held.size()), t(tune.size());
    for (std::int64_t k = 0; k < resamples; ++k) {
        for (auto& x : h) x = held[static_cast<std::size_t>(rng.range(0, static_cast<int>(held.size()) - 1))];
        for (auto& x : t) x = tune[static_cast<std::size_t>(rng.range(0, static_cast<int>(tune.size()) - 1))];
        diffs.push_back(xs::mean(h) - xs::mean(t));
    }
    std::int64_t below = 0, atMost = 0, atLeast = 0;
    for (double d : diffs) {
        below += d <= margin;
        atMost += d <= 0;
        atLeast += d >= 0;
    }
    Boot b;
    b.estimate = xs::mean(held) - xs::mean(tune);
    b.lo = xs::quantile7(diffs, 0.025);
    b.hi = xs::quantile7(diffs, 0.975);
    b.lower = xs::quantile7(diffs, 0.05);
    b.p = static_cast<double>(below + 1) / static_cast<double>(resamples + 1);
    b.pZero = std::min(1.0, static_cast<double>(2 * (std::min(atMost, atLeast) + 1)) / static_cast<double>(resamples + 1));
    return b;
}

double sd(const std::vector<double>& v) {
    if (v.size() <= 1) return 0.0;
    const double m = xs::mean(v);
    std::vector<double> sq;
    for (double x : v) sq.push_back(std::pow(x - m, 2.0));
    return std::pow(xs::pySum(sq) / static_cast<double>(v.size() - 1), 0.5);
}

double mdeFor(const std::vector<double>& held, const std::vector<double>& tune) {
    const double z = kZ95 + kZ80;
    const double a = sd(held), b = sd(tune);
    return z * std::pow(std::pow(a, 2.0) / static_cast<double>(held.size()) + std::pow(b, 2.0) / static_cast<double>(tune.size()), 0.5);
}

Json pair(double a, double b) {
    Json j = Json::array();
    j.push(Json(a));
    j.push(Json(b));
    return j;
}

EntryOutput analyze(const EntryInput& in) {
    EntryOutput out;
    const Json& steps = in.steps;
    const Json problem = get(steps, "problem");
    if (problem.isString()) {
        Json cov = Json::array();
        cov.push(obj({{"id", Json("sealed_briefs")}, {"set", Json("heldout")}, {"status", problem}}));
        out.result = obj({{"outcome", Json("not_estimable")}, {"reason", problem}, {"coverage", cov}});
        return out;
    }
    Analysis an{in, out};
    const std::int64_t resamples = in.c("RESAMPLES").asInt();
    const std::uint64_t bootSeed = static_cast<std::uint64_t>(in.c("BOOT_SEED").asInt());
    const double margin = in.c("MARGIN").asDouble();
    std::vector<Json> rows;
    for (const auto& u : needArray(steps, "units", "", "steps.json").asArray()) {
        const std::string set = u["set"].asString(), id = u["id"].asString();
        Json seeds = Json::array();
        std::vector<double> vals;
        for (const auto& s : u["seeds"].asArray()) {
            Json r = an.seedRow(u["attrs"], set, id, s);
            if (r["value"].isNumber()) vals.push_back(r["value"].asDouble());
            seeds.push(r);
        }
        const bool hasAttrs = u["attrs"].size() > 0;
        const std::string status = !hasAttrs ? "no_text_attribute" : (vals.empty() ? "no_seed" : "ok");
        rows.push_back(obj({{"set", u["set"]}, {"source", u["source"]}, {"id", u["id"]}, {"attrs", u["attrs"]},
                            {"seeds", seeds}, {"status", Json(status)},
                            {"value", status == "ok" ? Json(xs::mean(vals)) : Json()}}));
    }
    // the E57 equality check (its calls follow the prompt rows, as the old e57_check)
    const Json& e57 = needObject(steps, "e57", "", "steps.json");
    Json check;
    if (!e57["rows"].isArray()) {
        check = obj({{"status", Json("not_estimable")},
                     {"reason", Json("E57 has no recorded result with the seed-2026 P-text key count")}});
    } else {
        std::int64_t met = 0;
        for (const auto& r : e57["rows"].asArray()) {
            const Json row = an.seedRow(r["attrs"], "check", r["id"].asString(), r);
            met += truthy(get(row, "realised")) && keyMetTrue(row["realised"]["key"], r["full"]);
        }
        check = obj({{"status", Json(pyEq(Json(met), e57["recorded"]) ? "equal" : "differs")}, {"ours", Json(met)},
                     {"recorded", e57["recorded"]},
                     {"note", Json("E57 counts the prompts with a claude cell at seed 2026; E63 counts every tuning prompt")}});
    }
    std::vector<std::size_t> heldIdx, tuneIdx;
    for (std::size_t i = 0; i < rows.size(); ++i) (rows[i]["set"].asString() == "heldout" ? heldIdx : tuneIdx).push_back(i);
    std::vector<std::string> order;
    for (auto i : heldIdx) order.push_back(rows[i]["id"].asString());
    const Json der = order.size() > 1 ? derangement(order, static_cast<std::uint64_t>(in.c("DERANGEMENT_SEED").asInt())) : Json::object();
    std::map<std::string, std::size_t> byId;
    for (auto i : heldIdx) byId[rows[i]["id"].asString()] = i;  // the last row of an id, as the old dict
    for (auto i : heldIdx) {  // matched minus deranged: the same realisations judged against the partner's attributes
        Json& r = rows[i];
        const Json partner = get(der, r["id"].asString().c_str());
        const Json* p = nullptr;
        if (partner.isString() && byId.count(partner.asString())) p = &rows[byId[partner.asString()]];
        std::vector<double> vals;
        if (p)
            for (const auto& s : r["seeds"].asArray())
                if (truthy(get(s, "realised"))) {
                    const auto v = shareOf(verdicts(s["realised"], (*p)["attrs"]), kAttrs);
                    if (v) vals.push_back(*v);
                }
        const bool use = !vals.empty() && (*p)["attrs"].size() > 0;
        r["partner"] = partner;
        r["deranged_value"] = use ? Json(xs::mean(vals)) : Json();
    }
    Json prompts = Json::array();
    for (const auto& r : rows) prompts.push(r);
    writeRunJson(in, out, "prompts.json", prompts);
    Json orderJ = Json::array();
    for (const auto& o : order) orderJ.push(Json(o));
    writeRunJson(in, out, "derangement.json", obj({{"seed", in.c("DERANGEMENT_SEED")}, {"order", orderJ}, {"map", der}}));

    std::set<std::string> gset;
    for (const auto& r : rows)
        for (const auto& s : r["seeds"].asArray())
            if (truthy(get(s, "grammar"))) gset.insert(xs::pyStr(s["grammar"]));
    Json grammars = Json::array();
    for (const auto& g : gset) grammars.push(Json(g));
    std::vector<const Json*> held, tune;
    for (auto i : heldIdx) held.push_back(&rows[i]);
    for (auto i : tuneIdx) tune.push_back(&rows[i]);
    const std::vector<double> hv = values(held), tv = values(tune);
    Json excluded = Json::array(), refused = Json::array(), coverage = Json::array(), noText = Json::array();
    for (const auto& r : rows) {
        const std::string pre = r["set"].asString() + ":" + r["id"].asString();
        for (const auto& s : r["seeds"].asArray()) {
            const std::string uid = pre + ":" + std::to_string(s["seed"].asInt());
            if (s["status"].asString() == "excluded") excluded.push(obj({{"id", Json(uid)}, {"reason", Json("crash or timeout")}}));
            if (s["status"].asString() == "refused") refused.push(obj({{"id", Json(uid)}, {"exit", get(s, "exit")}}));
        }
        coverage.push(obj({{"id", r["id"]}, {"set", r["set"]}, {"source", r["source"]}, {"status", r["status"]}}));
        if (r["status"].asString() == "no_text_attribute") noText.push(Json(pre));
    }
    // exploratory secondaries: raw p per id, Holm step-down flags only
    Json sources = Json::object();
    std::vector<Json> secondaries;
    std::vector<double> pairs;
    for (const Json* r : held)
        if ((*r)["status"].asString() == "ok" && !(*r)["deranged_value"].isNull())
            pairs.push_back((*r)["value"].asDouble() - (*r)["deranged_value"].asDouble());
    Json derange = obj({{"id", Json("E63.derangement")}, {"n_units", Json(static_cast<std::int64_t>(pairs.size()))},
                        {"method", Json("wilcoxon_signed_rank_exact")}, {"alternative", Json("matched above deranged")},
                        {"p_raw", Json()}});
    if (pairs.size() >= 2) {
        const Json hl = xs::hodgesLehmann(pairs, static_cast<int>(resamples));
        derange["p_raw"] = xs::wilcoxonSignedRank(pairs)["p_greater"];
        derange["estimate"] = hl["estimate"];
        derange["interval"] = hl["interval"];
        derange["interval_method"] = Json("hodges_lehmann percentile bootstrap");
    }
    secondaries.push_back(derange);
    for (const char* src : {"committed", "sealed"}) {
        std::vector<double> sv;
        for (const Json* r : held)
            if ((*r)["source"].asString() == src && (*r)["status"].asString() == "ok") sv.push_back((*r)["value"].asDouble());
        Json row = obj({{"id", Json(std::string("E63.source_") + src)}, {"n_units", Json(static_cast<std::int64_t>(sv.size()))},
                        {"method", Json("percentile_bootstrap_ci")},
                        {"alternative", Json("two-sided, difference to the tuning rate")}, {"p_raw", Json()}});
        if (sv.size() >= 2 && tv.size() >= 2) {
            const Boot b = noninferiority(sv, tv, resamples, bootSeed, margin);
            row["p_raw"] = Json(b.pZero);
            row["estimate"] = Json(b.estimate);
            row["interval"] = pair(b.lo, b.hi);
            sources[src] = obj({{"status", Json("ok")}, {"n", Json(static_cast<std::int64_t>(sv.size()))},
                                {"rate", Json(xs::mean(sv))}, {"difference", Json(b.estimate)}});
        } else {
            sources[src] = obj({{"status", Json("not_estimable")}, {"n", Json(static_cast<std::int64_t>(sv.size()))},
                                {"reason", Json("fewer than 2 prompts with a value")}});
        }
        secondaries.push_back(row);
    }
    std::vector<xs::PCell> cells;
    for (const auto& x : secondaries)
        cells.emplace_back(x["id"], x["p_raw"].isNull() ? std::nullopt : std::optional<double>(x["p_raw"].asDouble()));
    const Json holm = xs::holm(cells);
    Json secJ = Json::array();
    for (std::size_t i = 0; i < secondaries.size(); ++i) {
        secondaries[i]["step_down_rejected"] = holm.asArray()[i]["rejected"];
        secJ.push(secondaries[i]);
    }
    Json perAttr = Json::object();
    for (const auto& k : kAttrs) {
        std::int64_t metN = 0, n = 0;
        for (const Json* r : held) {
            if (!(*r)["attrs"].contains(k)) continue;
            std::int64_t t = 0, len = 0;
            for (const auto& s : (*r)["seeds"].asArray())
                if (truthy(s["verdicts"]) && !s["verdicts"][k].isNull()) {
                    ++len;
                    t += s["verdicts"][k].asBool() ? 1 : 0;
                }
            if (!len) continue;
            ++n;
            metN += t * 2 > len;
        }
        Json iv;
        if (n) {
            const auto [lo, hi] = xs::wilson(metN, n);
            iv = pair(lo, hi);
        }
        perAttr[k] = obj({{"k", Json(metN)}, {"n", Json(n)}, {"interval", iv}});
    }
    const auto misses = [&](const char* field) {
        Json m = Json::object();
        for (const Json* r : held)
            for (const auto& s : (*r)["seeds"].asArray())
                if (truthy(get(s, field))) {
                    const std::string k = s[field].asString();
                    m[k] = Json((m.contains(k) ? m[k].asInt() : 0) + 1);
                }
        return m;
    };
    Json devs = Json::array();
    for (const auto& d : deviations()) devs.push(Json(d));
    Json secondary = obj({{"per_attribute", perAttr}, {"sources", sources},
                          {"misses", obj({{"key", misses("key_miss")}, {"tempo", misses("tempo_miss")}})},
                          {"e57_check", check}, {"grammar", grammars}, {"excluded", excluded}, {"refused", refused},
                          {"no_text_attribute", noText}, {"deviations", devs}});
    bool round1 = gset.count("round1") > 0;
    if (round1) {
        out.result = obj({{"outcome", Json("not_estimable")}, {"reason", Json("round1_grammar: P-text ran the Round 1 prompt grammar")},
                          {"coverage", coverage}, {"secondary", secondary}, {"secondaries", secJ}});
        return out;
    }
    if (hv.size() < 2 || tv.size() < 2) {
        out.result = obj({{"outcome", Json("not_estimable")}, {"coverage", coverage}, {"secondary", secondary}, {"secondaries", secJ},
                          {"reason", Json("fewer than 2 prompts with a value (held-out " + std::to_string(hv.size()) + ", tuning " +
                                          std::to_string(tv.size()) + ")")}});
        return out;
    }
    const Boot b = noninferiority(hv, tv, resamples, bootSeed, margin);
    const bool fallback = truthy(get(get(steps, "context"), "fallback_active"));
    Json primary = obj({
        {"metric", Json("prompt-level text-stated attribute satisfaction of P-text, held-out minus tuning")},
        {"estimate", Json(pyRound(b.estimate, 6))},
        {"interval", pair(pyRound(b.lo, 6), pyRound(b.hi, 6))},
        {"lower_one_sided_95", Json(pyRound(b.lower, 6))},
        {"margin", in.c("MARGIN")},
        {"p_raw", Json(b.p)},
        {"method", Json(fallback ? "percentile_bootstrap_ci (fallback)" : "percentile_bootstrap_ci")},
        {"n_units", Json(static_cast<std::int64_t>(hv.size()))},
        {"n_tuning", Json(static_cast<std::int64_t>(tv.size()))},
        {"rates", obj({{"heldout", Json(pyRound(xs::mean(hv), 6))}, {"tuning", Json(pyRound(xs::mean(tv), 6))}})},
        {"mde", Json(pyRound(mdeFor(hv, tv), 6))},
        {"mde_unit", Json("difference above the margin needed for power 0.8 (normal theory, observed prompt SDs)")},
        {"resamples", Json(resamples)},
        {"seed", in.c("BOOT_SEED")},
        {"grammar", grammars},
    });
    std::string outcome, reason;
    if (b.p < 0.05 && b.lower > margin) {
        outcome = "support";
    } else if (b.hi < margin) {
        outcome = "contrary";
        reason = "held-out coverage clearly below the tuning rate (upper bound below -0.15)";
    } else {
        outcome = "null";
        reason = "non-inferiority at margin 0.15 not shown with this n";
    }
    out.result = obj({{"outcome", Json(outcome)}, {"primary", primary}, {"secondaries", secJ}, {"secondary", secondary},
                      {"coverage", coverage}});
    if (!reason.empty()) out.result["reason"] = Json(reason);
    return out;
}

}  // namespace

EntryDef e63Entry() {
    EntryDef e;
    e.id = "E63";
    e.summary = "E63 parser-only route on held-out phrasings (MG-817, R6-226; MG-936)";
    e.constants = constants();
    e.methods = {"percentile_bootstrap_ci", "wilcoxon_signed_rank_exact", "hodges_lehmann", "wilson_ci", "holm"};
    e.deviations = deviations();
    e.analyze = analyze;
    return e;
}

}  // namespace mgevidence::entries
