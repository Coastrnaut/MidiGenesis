// MG-903 (Round 7 G7b): `studio stats power`, the command face of the stats.py power section (size_entry,
// freeze_problem and the power functions) in include/midigenesis/analysis/experiment_stats.h. Offline, read-only, no song
// needed. Contract: specs/903-mg-903-studio-stats-power/contracts/stats-power.md. Qt-free.
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "studio_core.h"
#include "studio_stats_shared.h"

#include "midigenesis/analysis/experiment_stats.h"

namespace mg::studio {

namespace {

using namespace stats_shared;

// Arguments each design test takes, with the stats.py defaults (data-model.md).
struct TestArgs {
    std::vector<std::string> required;
    std::map<std::string, Json> defaults;
    bool simulated = false;
    bool searchable = false;
};

const std::map<std::string, TestArgs>& designTests() {
    static const std::map<std::string, TestArgs> t = {
        {"wilcoxon", {{"n", "effect"}, {{"alpha", Json(0.05)}, {"search", Json(false)}}, true, true}},
        {"sign", {{"n", "effect"}, {{"alpha", Json(0.05)}, {"search", Json(false)}}, true, true}},
        {"mcnemar", {{"n", "p_b", "p_c"}, {{"alpha", Json(0.05)}, {"alternative", Json("greater")}, {"search", Json(false)}}, false, true}},
        {"tost", {{"n", "margin"}, {{"effect", Json(0.0)}, {"sd", Json(1.0)}, {"alpha", Json(0.05)}}}},
        {"binomial_less", {{"n", "p1", "p0"}, {{"alpha", Json(0.05)}}}},
        {"binomial_mde", {{"n", "p0"}, {{"alpha", Json(0.05)}, {"power", Json(xstats::kPowerTarget)}}}},
        {"wilson_halfwidth", {{"n", "p"}, {{"z", Json(xstats::kWilsonZ)}}}},
        {"newcombe_halfwidth", {{"n1", "p1", "n2", "p2"}, {{"z", Json(xstats::kWilsonZ)}}}},
        {"spearman_halfwidth", {{"n", "rho"}, {{"level", Json(0.95)}}}},
        {"retrodesign", {{"true_effect", "se"}, {{"alpha", Json(0.05)}}}},
        {"design_effect", {{"cluster_size"}, {{"icc", Json(xstats::kDefaultIcc)}}}},
        {"effective_n", {{"units"}, {{"cluster_size", Json(1)}, {"icc", Json(xstats::kDefaultIcc)}}}},
    };
    return t;
}

// The design with defaults filled in, or a refusal text.
std::string checkDesign(const Json& design, Json& out) {
    if (!design.isObject()) return "design must be an object with test and that test's arguments";
    if (!design["test"].isString()) return "design.test must be a string";
    const std::string test = design["test"].asString();
    const auto it = designTests().find(test);
    if (it == designTests().end())
        return "unknown design test '" + test +
               "' (wilcoxon, sign, mcnemar, tost, binomial_less, binomial_mde, wilson_halfwidth, newcombe_halfwidth, spearman_halfwidth, "
               "retrodesign, design_effect or effective_n)";
    const TestArgs& a = it->second;
    out = Json::object();
    out["test"] = test;
    for (const auto& [k, v] : design.asObject()) {
        if (k == "test") continue;
        const bool known = std::find(a.required.begin(), a.required.end(), k) != a.required.end() || a.defaults.count(k);
        if (!known) return "design test " + test + " takes no argument '" + k + "'";
        out[k] = v;
    }
    for (const auto& k : a.required)
        if (!out.contains(k)) return "design test " + test + " needs '" + k + "'";
    for (const auto& [k, v] : a.defaults)
        if (!out.contains(k)) out[k] = v;
    for (const auto& [k, v] : out.asObject()) {
        if (k == "test") continue;
        if (k == "n" || k == "n1" || k == "n2") {
            const std::int64_t lo = test == "binomial_mde" ? 0 : 1;
            if (!isIntIn(v, lo)) return "design." + k + " must be an integer of at least " + std::to_string(lo) + ", got " + v.dump();
        } else if (k == "search") {
            if (!v.isBool()) return "design.search must be true or false";
        } else if (k == "alternative") {
            const std::string s = v.asString("?");
            if (!v.isString() || (s != "greater" && s != "less" && s != "two-sided")) return "design.alternative must be greater, less or two-sided";
        } else if (k == "alpha" || k == "level" || k == "power") {
            if (!isUnit(v)) return "design." + k + " must be a number between 0 and 1, got " + v.dump();
        } else if (k == "p_b" || k == "p_c" || k == "p" || k == "p1" || k == "p2" || k == "p0") {
            if (!(isFiniteNumber(v) && v.asDouble() >= 0.0 && v.asDouble() <= 1.0)) return "design." + k + " must be a rate in [0, 1], got " + v.dump();
        } else if (!isFiniteNumber(v) || v.isBool()) {
            return "design." + k + " must be a finite number, got " + v.dump();
        }
    }
    if (out["search"].asBool() && !a.searchable) return "search is defined only for the wilcoxon, sign and mcnemar designs";
    return "";
}

double num(const Json& d, const char* k) { return xstats::pyNumber(d[k]); }

// The stats.py function of the design's test; bare numbers wrapped as {"value": x}. Echoed inputs keep the given JSON.
Json designRow(const Json& d, int reps, std::uint64_t seed, const Json& repsJ, const Json& seedJ) {
    const std::string test = d["test"].asString();
    auto value = [](double v) {
        Json r = Json::object();
        r["value"] = v;
        return r;
    };
    Json row;
    if (test == "wilcoxon" || test == "sign") {
        row = test == "wilcoxon" ? xstats::powerWilcoxon(d["n"].asInt(), num(d, "effect"), num(d, "alpha"), reps, seed)
                                 : xstats::powerSign(d["n"].asInt(), num(d, "effect"), num(d, "alpha"), reps, seed);
        for (const char* k : {"effect", "alpha"}) row[k] = d[k];
        row["reps"] = repsJ;
        row["seed"] = seedJ;
    } else if (test == "mcnemar") {
        row = xstats::powerMcnemar(d["n"].asInt(), num(d, "p_b"), num(d, "p_c"), num(d, "alpha"), d["alternative"].asString());
        for (const char* k : {"p_b", "p_c", "alpha"}) row[k] = d[k];
    } else if (test == "tost") {
        row = xstats::powerTost(d["n"].asInt(), num(d, "margin"), num(d, "effect"), num(d, "sd"), num(d, "alpha"));
        for (const char* k : {"margin", "effect", "alpha"}) row[k] = d[k];
    } else if (test == "retrodesign") {
        row = xstats::retrodesign(num(d, "true_effect"), num(d, "se"), num(d, "alpha"));
        for (const char* k : {"true_effect", "se", "alpha"}) row[k] = d[k];
    } else if (test == "binomial_less") {
        row = value(xstats::powerBinomialLess(d["n"].asInt(), num(d, "p1"), num(d, "p0"), num(d, "alpha")));
    } else if (test == "binomial_mde") {
        row = value(xstats::binomialMde(d["n"].asInt(), num(d, "p0"), num(d, "alpha"), num(d, "power")));
    } else if (test == "wilson_halfwidth") {
        row = value(xstats::wilsonHalfwidth(d["n"].asInt(), num(d, "p"), num(d, "z")));
    } else if (test == "newcombe_halfwidth") {
        row = value(xstats::newcombeHalfwidth(d["n1"].asInt(), num(d, "p1"), d["n2"].asInt(), num(d, "p2"), num(d, "z")));
    } else if (test == "spearman_halfwidth") {
        row = value(xstats::spearmanHalfwidth(d["n"].asInt(), num(d, "rho"), num(d, "level")));
    } else if (test == "design_effect") {
        row = value(xstats::designEffect(num(d, "cluster_size"), num(d, "icc")));
    } else {
        row = value(xstats::effectiveN(num(d, "units"), num(d, "cluster_size"), num(d, "icc")));
    }
    return row;
}

Result<Json> cmdPower(Invocation& inv) {
    auto merged = mergeData(inv.params);
    if (!merged.ok()) return merged;
    const Json p = merged.value();
    static const std::set<std::string> known = {"entry", "experiments", "units_text", "design", "searches", "reps", "seed"};
    for (const auto& [k, v] : p.asObject())
        if (!known.count(k)) return usage("unknown param '" + k + "'");
    const int forms = int(p.contains("entry")) + int(p.contains("units_text")) + int(p.contains("design"));
    if (forms != 1) return usage("give exactly one of entry, units_text or design");
    if (p.contains("experiments") && !p.contains("entry")) return usage("experiments goes with entry only");
    if (p.contains("searches") && p.contains("design")) return usage("searches goes with entry or units_text; a design takes design.search");
    if (p.contains("searches") && !p["searches"].isBool()) return usage("searches must be true or false");
    if (p.contains("reps") && !isIntIn(p["reps"], 1)) return usage("reps must be an integer of at least 1");
    if (p.contains("seed") && !isIntIn(p["seed"], 0)) return usage("seed must be a non-negative integer");
    const int reps = p.contains("reps") ? static_cast<int>(p["reps"].asInt()) : xstats::kPowerReps;
    const auto seed = p.contains("seed") ? static_cast<std::uint64_t>(p["seed"].asInt()) : xstats::kPowerSeed;
    const Json repsJ = p.contains("reps") ? p["reps"] : Json(xstats::kPowerReps);
    const Json seedJ = p.contains("seed") ? p["seed"] : Json(xstats::kPowerSeed);

    Json r = Json::object();
    r["schema"] = "mg.stats.power/1";
    try {
        if (p.contains("design")) {
            Json d;
            if (const std::string bad = checkDesign(p["design"], d); !bad.empty()) return usage(bad);
            const std::string test = d["test"].asString();
            const auto& args = designTests().at(test);
            if (!args.simulated && (p.contains("reps") || p.contains("seed")))
                return usage("reps and seed apply to the simulated designs (wilcoxon, sign) only");
            r["form"] = "design";
            r["test"] = test;
            r["row"] = designRow(d, reps, seed, repsJ, seedJ);
            r["n_for_power"] = Json();
            r["mde"] = Json();
            if (d["search"].asBool()) {
                const double alpha = num(d, "alpha");
                if (test == "mcnemar") {
                    const double b = num(d, "p_b"), c = num(d, "p_c");
                    const std::string alt = d["alternative"].asString();
                    const auto nf = xstats::nForPower([&](std::int64_t k) { return xstats::powerMcnemar(k, b, c, alpha, alt)["power"].asDouble(); },
                                                      xstats::kPowerTarget, 2000);
                    r["n_for_power"] = nf ? Json(*nf) : Json();
                } else {
                    const bool wilcoxon = test == "wilcoxon";
                    const int small = std::max(1000, reps / 5);
                    const double effect = num(d, "effect");
                    const std::int64_t n = d["n"].asInt();
                    auto sim = [&](std::int64_t k, double e) {
                        return (wilcoxon ? xstats::powerWilcoxon(k, e, alpha, small, seed) : xstats::powerSign(k, e, alpha, small, seed))["power"].asDouble();
                    };
                    const auto nf = xstats::nForPower([&](std::int64_t k) { return sim(k, effect); }, xstats::kPowerTarget, 1000);
                    r["n_for_power"] = nf ? Json(*nf) : Json();
                    const double v = xstats::mde([&](double e) { return sim(n, e); });
                    r["mde"] = std::isnan(v) ? Json() : Json(v);
                }
            }
        } else {
            std::string text;
            if (p.contains("entry")) {
                if (!p["entry"].isString()) return usage("entry must be a string such as E02");
                if (p.contains("experiments") && !p["experiments"].isString()) return usage("experiments must be a file path");
                // MG-1022: the experiments table is a research input the caller names (no docs default)
                if (auto m = missingInputs(p, {{"experiments", "experiments table"}})) return Result<Json>(*m);
                const std::string given = p["entry"].asString();
                const auto id = xstats::normalizeEntryId(given);
                if (!id) return usage("entry id " + xstats::pyReprString(given) + " is not E-NN");
                const std::string path = p["experiments"].asString();
                std::string bytes;
                if (!readFileBytes(path, bytes)) return Result<Json>::fail("studio.usage.data", "cannot read the experiments file");
                const auto field = xstats::entryField(bytes, *id);
                if (!field) return usage("no entry " + *id);
                text = *field;
                r["form"] = "entry";
                r["entry"] = *id;
            } else {
                if (!p["units_text"].isString()) return usage("units_text must be a string");
                text = p["units_text"].asString();
                r["form"] = "units";
            }
            const bool searches = p.contains("searches") ? p["searches"].asBool() : true;
            Json sizing = xstats::sizeEntry(text, reps, seed, searches);
            if (sizing.contains("reps")) sizing["reps"] = repsJ;
            if (sizing.contains("seed")) sizing["seed"] = seedJ;
            const auto problem = xstats::freezeProblem(sizing);
            r["sizing"] = sizing;
            r["freeze_problem"] = problem ? Json(*problem) : Json();
        }
    } catch (const std::invalid_argument& e) {
        return Result<Json>::fail("studio.usage.data", e.what());
    } catch (const std::exception& e) {
        return Result<Json>::fail("studio.stats.oracle_error", e.what());
    }
    Json overrides = Json::object();
    noteOverride(overrides, "POWER_REPS", xstats::kPowerReps, p["reps"]);
    noteOverride(overrides, "POWER_SEED", static_cast<std::int64_t>(xstats::kPowerSeed), p["seed"]);
    r["overrides"] = overrides;
    return r;
}

CatalogInfo powerCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {
        "data": {"type": "string", "description": "JSON object file with the same params; its keys fill the ones not given inline"},
        "entry": {"type": "string", "description": "entry form (--entry): an experiment id such as E02, E2 or E-02"},
        "experiments": {"type": "string", "description": "entry form only, required there (--experiments FILE): the experiments table (read only)"},
        "units_text": {"type": "string", "description": "units form: the text of an entry's 'Units, sample size and power or precision' field"},
        "design": {"type": "object", "description": "design form: {test, ...arguments}; tests wilcoxon and sign (n, effect, alpha 0.05, search false), mcnemar (n, p_b, p_c, alpha 0.05, alternative greater|less|two-sided, search false), tost (n, margin, effect 0.0, sd 1.0, alpha 0.05), binomial_less (n, p1, p0, alpha 0.05), binomial_mde (n >= 0, p0, alpha 0.05, power 0.8), wilson_halfwidth (n, p, z 1.959963984540054), newcombe_halfwidth (n1, p1, n2, p2, z), spearman_halfwidth (n, rho, level 0.95), retrodesign (true_effect, se, alpha 0.05), design_effect (cluster_size, icc 0.3), effective_n (units, cluster_size 1, icc 0.3)"},
        "searches": {"type": "boolean", "description": "entry and units forms: also search the n for power 0.8 and the MDE, default true"},
        "reps": {"type": "integer", "minimum": 1, "description": "simulation replications, default 10000 (POWER_REPS); entry, units and the wilcoxon/sign designs"},
        "seed": {"type": "integer", "minimum": 0, "description": "simulation seed, default 20261203 (POWER_SEED); entry, units and the wilcoxon/sign designs"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "form", "overrides"],
        "description": "Keys outside the schema subset: freeze_problem (entry and units forms; the stats.py freeze_problem refusal text, or null), n_for_power (design form; the smallest n with power 0.8 or more, or null when not searched or not reached), mde (design form; the minimum detectable effect, or null when not searched, not reached or McNemar).",
        "properties": {
        "schema": {"type": "string", "enum": ["mg.stats.power/1"]},
        "form": {"type": "string", "enum": ["entry", "units", "design"]},
        "entry": {"type": "string", "description": "entry form: the normalized id (E + at least two digits)"},
        "sizing": {"type": "object", "description": "entry and units forms: stats.py size_entry(text, reps, seed, searches), None as null"},
        "test": {"type": "string", "description": "design form: the design test"},
        "row": {"type": "object", "description": "design form: the stats.py function result ({value: x} for functions returning a number; NaN and infinities as null)"},
        "overrides": {"type": "object", "description": "registered constants given another value: {NAME: {registered, given}}"}}})js");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "stats", "power", "--params", R"({"design": {"test": "retrodesign", "true_effect": 0.2, "se": 0.1}})", "--json"}, 0,
                   "Gelman-Carlin power, type S and type M of a design"},
                  {{"studio", "stats", "power", "--params", R"({"units_text": "n = 24 songs, Wilcoxon signed-rank, one-sided alpha 0.05, d 0.6", "searches": false})",
                    "--reps", "2000", "--json"}, 0, "sizes an entry's units text as the freeze gate does"},
                  {{"studio", "stats", "power", "--params", R"({"design": {"test": "ttest", "n": 3}})", "--json"}, 2, "an unknown design test is refused"},
                  {{"studio", "stats", "power", "--entry", "E-x", "--experiments", "{outdir}/experiments.md", "--json"}, 2,
                   "an entry id that is not E-NN is refused"},
                  {{"studio", "stats", "power", "--entry", "E02", "--json"}, 2,
                   "the entry form without --experiments is studio.usage.input_missing"}};
    return c;
}

}  // namespace

void addStatsPowerCommand(Registry& r) {
    CommandRow pw{"stats power", "power, MDE, design analysis and entry sizing equal to stats.py size_entry and freeze_problem (no song needed)",
                  nullptr, false, {0, 1, 2}, cmdPower};
    pw.catalog = powerCatalog();
    pw.songOptional = true;
    r.add(std::move(pw));
}

}  // namespace mg::studio
