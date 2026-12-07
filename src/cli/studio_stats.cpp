// MG-898..MG-902 (Round 7 G7a): the `studio stats` group, the command face of the stats.py C++ port
// (include/midigenesis/analysis/experiment_stats.h). Offline, read-only, no song needed; results in the mg.studio.cli/1
// envelope. Contracts: specs/898-*/contracts/stats-describe.md and the contracts of MG-899..MG-902. Qt-free.
#include <cmath>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "studio_core.h"

#include "midigenesis/analysis/experiment_stats.h"

namespace mg::studio {

namespace {

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();  // a literal that does not parse leaves the record incomplete (catalog check)
}

// ---------------------------------------------------------------- stats describe (MG-898)
Result<Json> cmdDescribe(Invocation& inv) {
    (void)inv;
    Json r = Json::object();
    r["schema"] = "mg.stats.describe/1";
    r["source"] = "scripts/experiments/stats.py";
    r["constants"] = xstats::registeredConstants();
    Json m = Json::object();
    for (const auto& [id, fn] : xstats::validatedMethods()) m[id] = fn;
    r["validated_methods"] = m;
    Json t = Json::object();
    t["closed"] = xstats::kToleranceClosed;
    t["resampled"] = xstats::kToleranceResampled;
    r["tolerance"] = t;
    Json g = Json::object();
    g["bootstrap"] = "xoshiro256** RandomStream (splitmix64 seeding), stats.py _draw";
    g["power_permutation_multiverse"] = "MT19937 random.Random port (CPython 3.12)";
    r["generators"] = g;
    return r;
}

CatalogInfo describeCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "source", "constants", "validated_methods", "tolerance", "generators"],
        "properties": {
        "schema": {"type": "string", "enum": ["mg.stats.describe/1"]},
        "source": {"type": "string"},
        "constants": {"type": "object", "description": "every registered constant of the statistics module under its stats.py name (one source, research B1)"},
        "validated_methods": {"type": "object", "description": "validated method id -> stats.py function (VALIDATED_METHODS)"},
        "tolerance": {"type": "object", "required": ["closed", "resampled"], "properties": {"closed": {"type": "number"}, "resampled": {"type": "number"}}},
        "generators": {"type": "object", "required": ["bootstrap", "power_permutation_multiverse"], "properties": {
            "bootstrap": {"type": "string"}, "power_permutation_multiverse": {"type": "string"}}}}})js");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "stats", "describe", "--json"}, 0, "registered constants and validated method ids of the statistics module"},
                  {{"studio", "stats", "describe", "extra", "--json"}, 2, "an extra word is a usage error"}};
    return c;
}

// ---------------------------------------------------------------- shared input handling (MG-899..MG-902)
Result<Json> usage(const std::string& message) { return Result<Json>::fail("studio.usage.params", message); }

// --data FILE: a JSON object whose keys fill the params not given inline; a key given in both is refused.
Result<Json> mergeData(const Json& given) {
    Json p = given.isObject() ? given : Json::object();
    if (!p.contains("data")) return p;
    if (!p["data"].isString()) return usage("data must be a file path");
    const std::string path = p["data"].asString();
    std::ifstream in(path, std::ios::binary);
    if (!in) return Result<Json>::fail("studio.usage.data", "cannot read the data file " + path);
    std::ostringstream ss;
    ss << in.rdbuf();
    auto doc = Json::parse(ss.str());
    if (!doc.ok() || !doc.value().isObject()) return Result<Json>::fail("studio.usage.data", "the data file must hold one JSON object");
    Json out = Json::object();
    for (const auto& [k, v] : p.asObject())
        if (k != "data") out[k] = v;
    for (const auto& [k, v] : doc.value().asObject()) {
        if (k == "data" || out.contains(k)) return usage("'" + k + "' is given both inline and in the data file");
        out[k] = v;
    }
    return out;
}

std::vector<double> numbersOf(const Json& a) {
    std::vector<double> v;
    for (const auto& x : a.asArray()) v.push_back(xstats::isPyNumber(x) ? xstats::pyNumber(x) : std::nan(""));
    return v;
}

bool isIntIn(const Json& v, std::int64_t lo) { return v.isInt() && v.asInt() >= lo; }
bool isUnit(const Json& v) { return v.isNumber() && v.asDouble() > 0.0 && v.asDouble() < 1.0; }

// Registered constant given another value: {"NAME": {"registered": r, "given": g}} (MG-898 FR-011, research B1).
void noteOverride(Json& overrides, const char* name, std::int64_t registered, const Json& given) {
    if (given.isNull() || given.asInt() == registered) return;
    Json o = Json::object();
    o["registered"] = registered;
    o["given"] = given;
    overrides[name] = o;
}

// ---------------------------------------------------------------- stats paired (MG-899)
Result<Json> cmdPaired(Invocation& inv) {
    auto merged = mergeData(inv.params);
    if (!merged.ok()) return merged;
    const Json p = merged.value();
    static const std::set<std::string> known = {"diffs", "clusters", "test", "zero_method", "alternative", "hl", "resamples", "seed",
                                                "level", "mde_power", "alpha", "reps", "tost_margin"};
    for (const auto& [k, v] : p.asObject())
        if (!known.count(k)) return usage("unknown param '" + k + "'");
    const bool haveDiffs = p.contains("diffs"), haveClusters = p.contains("clusters");
    if (haveDiffs == haveClusters) return usage("give exactly one of diffs or clusters");
    std::vector<double> diffs;
    std::vector<std::vector<double>> clusters;
    if (haveDiffs) {
        if (!p["diffs"].isArray()) return usage("diffs must be a list of numbers");
        diffs = numbersOf(p["diffs"]);
    } else {
        if (!p["clusters"].isArray()) return usage("clusters must be a list of lists of numbers");
        for (const auto& c : p["clusters"].asArray()) {
            if (!c.isArray()) return usage("clusters must be a list of lists of numbers");
            clusters.push_back(numbersOf(c));
            diffs.insert(diffs.end(), clusters.back().begin(), clusters.back().end());
        }
    }
    const std::string test = p.contains("test") ? p["test"].asString("?") : "wilcoxon";
    if (test != "wilcoxon" && test != "sign" && test != "permutation") return usage("test must be wilcoxon, sign or permutation");
    const std::string alternative = p.contains("alternative") ? p["alternative"].asString("?") : "two-sided";
    if (alternative != "two-sided" && alternative != "greater" && alternative != "less")
        return usage("alternative must be two-sided, greater or less");
    if (test == "permutation" && alternative != "two-sided") return usage("the permutation test is two-sided only");
    std::string zeroMethod = test == "sign" ? "drop" : "wilcox";
    if (p.contains("zero_method")) {
        zeroMethod = p["zero_method"].asString("?");
        const bool ok = (test == "wilcoxon" && (zeroMethod == "wilcox" || zeroMethod == "pratt")) ||
                        (test == "sign" && (zeroMethod == "drop" || zeroMethod == "pratt"));
        if (!ok) return usage("zero_method must be wilcox or pratt (wilcoxon) or drop or pratt (sign); the permutation test takes none");
    }
    if (p.contains("hl") && !p["hl"].isBool()) return usage("hl must be true or false");
    for (const char* k : {"resamples", "reps"})
        if (p.contains(k) && !isIntIn(p[k], 1)) return usage(std::string(k) + " must be an integer of at least 1");
    if (p.contains("seed") && !isIntIn(p["seed"], 0)) return usage("seed must be a non-negative integer");
    for (const char* k : {"level", "mde_power", "alpha"})
        if (p.contains(k) && !isUnit(p[k])) return usage(std::string(k) + " must be a number between 0 and 1");
    if (p.contains("tost_margin") && !(p["tost_margin"].isNumber() && std::isfinite(p["tost_margin"].asDouble()) && p["tost_margin"].asDouble() > 0))
        return usage("margin must be a positive number, got " + p["tost_margin"].dump());

    const int resamples = p.contains("resamples") ? static_cast<int>(p["resamples"].asInt()) : xstats::kBootstrapResamples;
    const int reps = p.contains("reps") ? static_cast<int>(p["reps"].asInt()) : xstats::kPowerReps;
    const auto seed = p.contains("seed") ? static_cast<std::uint64_t>(p["seed"].asInt()) : xstats::kBootstrapSeed;
    const double level = p.contains("level") ? p["level"].asDouble() : 0.95;

    Json r = Json::object();
    r["schema"] = "mg.stats.paired/1";
    r["test"] = test;
    r["alternative"] = alternative;
    try {
        const std::vector<double> d = xstats::finite(diffs);
        Json t;
        if (test == "wilcoxon") {
            t = xstats::wilcoxonSignedRank(diffs, zeroMethod);
            r["method"] = "wilcoxon_signed_rank_exact";
        } else if (test == "sign") {
            t = xstats::signTest(diffs, zeroMethod);
            r["method"] = "sign_test";
        } else {
            t = xstats::permutationTest(diffs, p.contains("seed") ? seed : xstats::kMultiverseSeed, xstats::kPermutationFlips);
            r["method"] = "permutation_test";
        }
        if (test != "permutation") r["zero_method"] = zeroMethod;
        std::int64_t zeros = 0;
        for (double x : d) zeros += x == 0.0;
        r["test_result"] = t;
        r["n"] = t["n"];
        r["pairs"] = static_cast<std::int64_t>(d.size());
        r["zeros"] = zeros;
        r["p_two_sided"] = t["p_two_sided"];
        r["p_greater"] = test == "permutation" ? Json() : t["p_greater"];
        r["p_less"] = test == "permutation" ? Json() : t["p_less"];
        r["p"] = alternative == "two-sided" ? t["p_two_sided"] : alternative == "greater" ? t["p_greater"] : t["p_less"];
        r["estimable"] = !d.empty() && zeros < static_cast<std::int64_t>(d.size());
        if (d.empty())
            r["reason"] = "no units";
        else if (zeros == static_cast<std::int64_t>(d.size()))
            r["reason"] = "no non-zero differences";
        if (p["hl"].asBool())
            r["hl"] = haveClusters ? xstats::hodgesLehmannClustered(clusters, resamples, seed, level) : xstats::hodgesLehmann(diffs, resamples, seed, level);
        if (p.contains("mde_power")) {
            const double target = p["mde_power"].asDouble();
            const double alpha = p.contains("alpha") ? p["alpha"].asDouble() : 0.05;
            const auto n = static_cast<std::int64_t>(d.size());
            const double v = xstats::mde([&](double e) { return xstats::powerWilcoxon(n, e, alpha, reps, xstats::kPowerSeed)["power"].asDouble(); },
                                         target, 0.0, 5.0, 0.005);
            Json m = Json::object();
            m["reached"] = !std::isnan(v);
            m["value"] = std::isnan(v) ? 5.0 : v;
            m["note"] = std::isnan(v) ? Json("power " + xstats::pyFormatG(target) + " not reached for d <= 5 at n = " + std::to_string(n) +
                                             "; the value is the search bound")
                                      : Json();
            m["n"] = n;
            m["target"] = target;
            m["alpha"] = alpha;
            m["reps"] = reps;
            m["seed"] = xstats::kPowerSeed;
            m["bound"] = 5.0;
            m["tol"] = 0.005;
            m["test"] = "wilcoxon_signed_rank (one-sided, p_greater)";
            r["mde"] = m;
        }
        if (p.contains("tost_margin")) r["tost"] = xstats::tostPaired(diffs, p["tost_margin"].asDouble(), p["tost_margin"].isInt());
    } catch (const std::invalid_argument& e) {
        return usage(e.what());
    } catch (const std::exception& e) {
        return Result<Json>::fail("studio.stats.oracle_error", e.what());
    }
    Json overrides = Json::object();
    noteOverride(overrides, "BOOTSTRAP_RESAMPLES", xstats::kBootstrapResamples, p["resamples"]);
    noteOverride(overrides, test == "permutation" ? "MULTIVERSE_SEED" : "BOOTSTRAP_SEED", static_cast<std::int64_t>(xstats::kBootstrapSeed), p["seed"]);
    noteOverride(overrides, "POWER_REPS", xstats::kPowerReps, p["reps"]);
    if (overrides.size() > 0) r["overrides"] = overrides;
    return r;
}

CatalogInfo pairedCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {
        "data": {"type": "string", "description": "JSON object file with the same params; its keys fill the ones not given inline"},
        "diffs": {"type": "array", "description": "paired differences (non-finite and non-numeric entries are dropped, as stats.py _finite)"},
        "clusters": {"type": "array", "items": {"type": "array"}, "description": "differences per cluster; tests use them flattened, hl the cluster bootstrap"},
        "test": {"type": "string", "enum": ["wilcoxon", "sign", "permutation"]},
        "zero_method": {"type": "string", "enum": ["wilcox", "pratt", "drop"]},
        "alternative": {"type": "string", "enum": ["two-sided", "greater", "less"]},
        "hl": {"type": "boolean"},
        "resamples": {"type": "integer", "minimum": 1},
        "seed": {"type": "integer", "minimum": 0},
        "level": {"type": "number", "exclusiveMinimum": 0, "exclusiveMaximum": 1},
        "mde_power": {"type": "number", "exclusiveMinimum": 0, "exclusiveMaximum": 1},
        "alpha": {"type": "number", "exclusiveMinimum": 0, "exclusiveMaximum": 1},
        "reps": {"type": "integer", "minimum": 1},
        "tost_margin": {"type": "number", "exclusiveMinimum": 0}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "test", "method", "alternative", "n", "pairs", "zeros", "p_two_sided", "p_greater", "p_less", "p", "test_result", "estimable"],
        "properties": {
        "schema": {"type": "string", "enum": ["mg.stats.paired/1"]},
        "test": {"type": "string", "enum": ["wilcoxon", "sign", "permutation"]},
        "method": {"type": "string", "description": "validated method id (wilcoxon_signed_rank_exact, sign_test, permutation_test)"},
        "alternative": {"type": "string"},
        "zero_method": {"type": "string"},
        "n": {"type": "integer"}, "pairs": {"type": "integer"}, "zeros": {"type": "integer"},
        "p_two_sided": {"type": ["number", "null"]}, "p_greater": {"type": ["number", "null"]}, "p_less": {"type": ["number", "null"]},
        "p": {"type": ["number", "null"], "description": "the p value of the chosen alternative"},
        "test_result": {"type": "object", "description": "the full stats.py output of the test"},
        "estimable": {"type": "boolean"},
        "reason": {"type": "string", "description": "why the input is not estimable (no units; no non-zero differences)"},
        "hl": {"type": "object", "description": "stats.py hodges_lehmann row"},
        "mde": {"type": "object", "description": "MDE of the one-sided Wilcoxon test (value, reached, note, n, target, alpha, reps, seed, bound, tol)"},
        "tost": {"type": "object", "description": "stats.py tost_paired row"},
        "overrides": {"type": "object", "description": "registered constants given another value: {NAME: {registered, given}}"}}})js");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "stats", "paired", "--params", R"({"diffs": [0.4, -0.1, 0.7, 0.2, 0.0, 0.5]})", "--json"}, 0,
                   "Wilcoxon signed-rank test of paired differences"},
                  {{"studio", "stats", "paired", "--params", R"({"diffs": [0.4, -0.1, 0.7], "test": "ttest"})", "--json"}, 2,
                   "an unknown test is refused"}};
    return c;
}

// ---------------------------------------------------------------- stats proportion (MG-900)
constexpr std::int64_t kCountBound = 10000;  // exact-arithmetic bound of the command (specs/900-*/research.md D5)

Result<Json> cmdProportion(Invocation& inv) {
    auto merged = mergeData(inv.params);
    if (!merged.ok()) return merged;
    const Json p = merged.value();
    static const std::set<std::string> known = {"k", "n", "p0", "a", "b", "c", "d", "k1", "n1", "k2", "n2",
                                                "alternative", "level", "mde_power", "alpha"};
    for (const auto& [k, v] : p.asObject())
        if (!known.count(k)) return usage("unknown param '" + k + "'");
    auto has = [&](std::initializer_list<const char*> keys) {
        int n = 0;
        for (const char* k : keys) n += p.contains(k) ? 1 : 0;
        return n;
    };
    const int single = has({"k", "n"}), paired = has({"a", "b", "c", "d"}), indep = has({"k1", "n1", "k2", "n2"});
    const int forms = (single > 0) + (paired > 0) + (indep > 0);
    if (forms != 1) return usage("give exactly one count form: k and n; a, b, c and d; or k1, n1, k2 and n2");
    if ((single && single != 2) || (paired && paired != 4) || (indep && indep != 4))
        return usage("a count form needs all its counts (k, n | a, b, c, d | k1, n1, k2, n2)");
    const std::string form = single ? "single" : paired ? "paired" : "independent";
    if (form != "single")
        for (const char* k : {"p0", "mde_power", "alpha"})
            if (p.contains(k)) return usage(std::string(k) + " belongs to the single form (k, n)");
    std::map<std::string, std::int64_t> cnt;
    for (const auto& [k, v] : p.asObject()) {
        if (k.size() > 2 || k == "p0") continue;  // counts are the one- and two-letter keys other than p0
        if (!v.isInt()) return usage("count '" + k + "' must be a JSON integer, got " + v.dump());
        if (v.asInt() < 0) return usage("count '" + k + "' must not be negative");
        if (v.asInt() > kCountBound) return usage("count '" + k + "' is above the bound 10000 of this command");
        cnt[k] = v.asInt();
    }
    if (form == "single" && cnt["k"] > cnt["n"]) return usage("k must not exceed n");
    if (form == "independent" && (cnt["k1"] > cnt["n1"] || cnt["k2"] > cnt["n2"])) return usage("k1 must not exceed n1, nor k2 n2");
    const std::int64_t total = form == "single" ? cnt["n"] : form == "paired" ? cnt["a"] + cnt["b"] + cnt["c"] + cnt["d"] : cnt["n1"] + cnt["n2"];
    if (total > kCountBound) return usage("the total count " + std::to_string(total) + " is above the bound 10000 of this command");
    if (p.contains("p0") && !(p["p0"].isNumber() && p["p0"].asDouble() >= 0.0 && p["p0"].asDouble() <= 1.0))
        return usage("p0 must be a number between 0 and 1");
    const std::string alternative = p.contains("alternative") ? p["alternative"].asString("?") : "two-sided";
    if (alternative != "two-sided" && alternative != "greater" && alternative != "less")
        return usage("alternative must be two-sided, greater or less");
    for (const char* k : {"level", "mde_power", "alpha"})
        if (p.contains(k) && !isUnit(p[k])) return usage(std::string(k) + " must be a number between 0 and 1");
    const double level = p.contains("level") ? p["level"].asDouble() : 0.95;
    auto pick = [&](const Json& t) {
        return alternative == "two-sided" ? t["p_two_sided"] : alternative == "greater" ? t["p_greater"] : t["p_less"];
    };

    Json r = Json::object();
    r["schema"] = "mg.stats.proportion/1";
    r["form"] = form;
    r["alternative"] = alternative;
    r["level"] = level;
    Json overrides = Json::object();
    try {
        if (form == "single") {
            const std::int64_t k = cnt["k"], n = cnt["n"];
            const double p0 = p.contains("p0") ? p["p0"].asDouble() : 0.5;
            r["k"] = k;
            r["n"] = n;
            r["p0"] = p0;
            r["estimate"] = n > 0 ? static_cast<double>(k) / static_cast<double>(n) : xstats::kNaN;
            const auto w = xstats::wilson(k, n, level == 0.95 ? xstats::kWilsonZ : xstats::zOf(level));
            Json wj = Json::array();
            wj.push(w.first);
            wj.push(w.second);
            r["wilson"] = wj;
            const auto cp = xstats::clopperPearson(k, n, level);
            Json cj = Json::array();
            cj.push(cp.first);
            cj.push(cp.second);
            r["clopper_pearson"] = cj;
            const Json b = xstats::binomialExact(k, n, p0);
            r["binomial"] = b;
            r["rule_of_three"] = xstats::ruleOfThree(k, n);
            r["p"] = pick(b);
            r["estimable"] = n > 0;
            r["reason"] = n > 0 ? Json() : Json("no trials");
            if (p.contains("mde_power")) {
                const double power = p["mde_power"].asDouble();
                const double alpha = p.contains("alpha") ? p["alpha"].asDouble() : 0.05;
                const double v = xstats::binomialMde(n, p0, alpha, power);
                Json m = Json::object();
                m["value"] = std::isnan(v) ? Json() : Json(v);
                m["power"] = power;
                m["alpha"] = alpha;
                m["p0"] = p0;
                m["n"] = n;
                m["note"] = std::isnan(v) ? Json("no test of size n can reject at this power") : Json();
                r["mde"] = m;
                if (power != xstats::kPowerTarget) {
                    Json o = Json::object();
                    o["registered"] = xstats::kPowerTarget;
                    o["given"] = power;
                    overrides["POWER_TARGET"] = o;
                }
            }
        } else if (form == "paired") {
            const std::int64_t a = cnt["a"], b = cnt["b"], c = cnt["c"], d = cnt["d"];
            r["a"] = a;
            r["b"] = b;
            r["c"] = c;
            r["d"] = d;
            Json m = Json::object();
            m["p_two_sided"] = xstats::mcnemarExact(b, c, "two-sided");
            m["p_greater"] = xstats::mcnemarExact(b, c, "greater");
            m["p_less"] = xstats::mcnemarExact(b, c, "less");
            m["p"] = pick(m);
            m["b"] = b;
            m["c"] = c;
            m["n_discordant"] = b + c;
            r["mcnemar"] = m;
            r["risk_difference"] = xstats::pairedRiskDifference(a, b, c, d, level);
            r["odds_ratio"] = xstats::mcnemarOddsRatio(b, c, level);
            r["p"] = m["p"];
            r["estimable"] = total > 0;
            r["reason"] = total > 0 ? Json() : Json("no pairs");
        } else {
            const std::int64_t k1 = cnt["k1"], n1 = cnt["n1"], k2 = cnt["k2"], n2 = cnt["n2"];
            r["k1"] = k1;
            r["n1"] = n1;
            r["k2"] = k2;
            r["n2"] = n2;
            r["risk_difference"] = xstats::riskDifference(k1, n1, k2, n2, level);
            const Json f = xstats::fisherExact(k1, n1 - k1, k2, n2 - k2);
            r["fisher"] = f;
            r["p"] = pick(f);
            r["estimable"] = n1 > 0 && n2 > 0;
            r["reason"] = n1 > 0 && n2 > 0 ? Json() : Json("an arm is empty");
        }
    } catch (const std::overflow_error& e) {
        return Result<Json>::fail("studio.stats.oracle_error", std::string("OverflowError: ") + e.what() + " (stats.py raises here)");
    } catch (const std::exception& e) {
        return Result<Json>::fail("studio.stats.oracle_error", e.what());
    }
    r["overrides"] = overrides;
    return r;
}

CatalogInfo proportionCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {
        "data": {"type": "string", "description": "JSON object file with the same params; its keys fill the ones not given inline"},
        "k": {"type": "integer", "minimum": 0, "maximum": 10000, "description": "single form: successes"},
        "n": {"type": "integer", "minimum": 0, "maximum": 10000, "description": "single form: trials"},
        "p0": {"type": "number", "minimum": 0, "maximum": 1, "description": "single form: null rate of the binomial test (default 0.5)"},
        "a": {"type": "integer", "minimum": 0, "description": "paired table: both arms succeed"},
        "b": {"type": "integer", "minimum": 0, "description": "paired table: arm 1 only"},
        "c": {"type": "integer", "minimum": 0, "description": "paired table: arm 2 only"},
        "d": {"type": "integer", "minimum": 0, "description": "paired table: neither"},
        "k1": {"type": "integer", "minimum": 0}, "n1": {"type": "integer", "minimum": 0},
        "k2": {"type": "integer", "minimum": 0}, "n2": {"type": "integer", "minimum": 0},
        "alternative": {"type": "string", "enum": ["two-sided", "greater", "less"]},
        "level": {"type": "number", "exclusiveMinimum": 0, "exclusiveMaximum": 1},
        "mde_power": {"type": "number", "exclusiveMinimum": 0, "exclusiveMaximum": 1, "description": "single form: binomial MDE at this power"},
        "alpha": {"type": "number", "exclusiveMinimum": 0, "exclusiveMaximum": 1, "description": "single form: MDE level (default 0.05)"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "form", "alternative", "level", "p", "estimable", "reason", "overrides"],
        "properties": {
        "schema": {"type": "string", "enum": ["mg.stats.proportion/1"]},
        "form": {"type": "string", "enum": ["single", "paired", "independent"]},
        "alternative": {"type": "string"},
        "level": {"type": "number"},
        "p": {"type": ["number", "null"], "description": "p of the chosen alternative from the form's test (binomial, McNemar, Fisher)"},
        "estimable": {"type": "boolean"},
        "reason": {"type": ["string", "null"], "description": "no trials; no pairs; an arm is empty"},
        "overrides": {"type": "object", "description": "registered constants given another value: {NAME: {registered, given}}"},
        "k": {"type": "integer"}, "n": {"type": "integer"}, "p0": {"type": "number"},
        "estimate": {"type": ["number", "null"], "description": "k / n"},
        "wilson": {"type": "array", "description": "stats.py wilson [low, high]"},
        "clopper_pearson": {"type": "array", "description": "stats.py clopper_pearson [low, high]"},
        "binomial": {"type": "object", "description": "stats.py binomial_exact output"},
        "rule_of_three": {"type": "object", "description": "stats.py rule_of_three output"},
        "mde": {"type": "object", "description": "binomial MDE {value, power, alpha, p0, n, note}"},
        "a": {"type": "integer"}, "b": {"type": "integer"}, "c": {"type": "integer"}, "d": {"type": "integer"},
        "mcnemar": {"type": "object", "description": "stats.py mcnemar_exact {p, p_two_sided, p_greater, p_less, b, c, n_discordant}"},
        "odds_ratio": {"type": "object", "description": "stats.py mcnemar_odds_ratio row"},
        "k1": {"type": "integer"}, "n1": {"type": "integer"}, "k2": {"type": "integer"}, "n2": {"type": "integer"},
        "risk_difference": {"type": "object", "description": "stats.py risk_difference (independent) or paired_risk_difference (paired) row"},
        "fisher": {"type": "object", "description": "stats.py fisher_exact output"}}})js");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "stats", "proportion", "--params", R"({"k": 3, "n": 20})", "--json"}, 0,
                   "Wilson and Clopper-Pearson intervals, exact binomial test and rule of three of 3 in 20"},
                  {{"studio", "stats", "proportion", "--params", R"({"k": 3})", "--json"}, 2, "a count form needs all its counts"}};
    return c;
}

}  // namespace

void addStatsCommands(Registry& r) {
    CommandRow d{"stats describe", "registered constants and validated method ids of the experiment statistics module (no song needed)", nullptr,
                 false, {0, 1, 2}, cmdDescribe};
    d.catalog = describeCatalog();
    d.songOptional = true;
    r.add(std::move(d));
    CommandRow pr{"stats paired", "paired tests (Wilcoxon, sign, permutation), Hodges-Lehmann, MDE and TOST equal to stats.py (no song needed)",
                  nullptr, false, {0, 1, 2}, cmdPaired};
    pr.catalog = pairedCatalog();
    pr.songOptional = true;
    r.add(std::move(pr));
    CommandRow po{"stats proportion",
                  "Wilson, Clopper-Pearson, exact binomial, rule of three, McNemar, Fisher, Newcombe and binomial MDE equal to stats.py (no song needed)",
                  nullptr, false, {0, 1, 2}, cmdProportion};
    po.catalog = proportionCatalog();
    po.songOptional = true;
    r.add(std::move(po));
}

}  // namespace mg::studio
