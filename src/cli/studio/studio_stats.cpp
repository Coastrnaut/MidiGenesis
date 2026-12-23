// MG-898..MG-902 (Round 7 G7a): the `studio stats` group, the command face of the stats.py C++ port
// (include/midigenesis/analysis/experiment_stats.h). Offline, read-only, no song needed; results in the mg.studio.cli/1
// envelope. Contracts: specs/898-*/contracts/stats-describe.md and the contracts of MG-899..MG-902. Qt-free.
#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "studio_core.h"
#include "studio_stats_shared.h"

#include "midigenesis/analysis/experiment_stats.h"

namespace mg::studio {

namespace {

using namespace stats_shared;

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

// shared input handling (MG-899..MG-902): studio_stats_shared.h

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
        // MG-1919: matched-pairs rank-biserial r = (W+ - W-)/(W+ + W-) over the non-zero differences (mid-ranks);
        // the Pratt zero method names it rank_biserial_pratt. Null when W+ + W- = 0 (reason above).
        {
            const bool pratt = zeroMethod == "pratt" && test != "permutation";
            const xstats::SignedRanks sr = xstats::signedRanks(d, pratt ? "pratt" : "wilcox");
            const double total = sr.wPlus + sr.wMinus;
            r[pratt ? "rank_biserial_pratt" : "rank_biserial"] = total > 0 ? Json(xstats::rankBiserial(sr)) : Json();
        }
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
        "diffs": {"type": "array", "items": {"type": "number"}, "description": "paired differences (inline entries are numbers; a --data file may also hold null or non-numeric entries, dropped as stats.py _finite)"},
        "clusters": {"type": "array", "items": {"type": "array", "items": {"type": "number"}}, "description": "differences per cluster; tests use them flattened, hl the cluster bootstrap (inline entries are numbers; a --data file may also hold null or non-numeric entries, dropped as stats.py _finite)"},
        "test": {"type": "string", "enum": ["wilcoxon", "sign", "permutation"]},
        "zero_method": {"type": "string", "enum": ["wilcox", "pratt", "drop"]},
        "alternative": {"type": "string", "enum": ["two-sided", "greater", "less"]},
        "hl": {"type": "boolean"},
        "resamples": {"type": "integer", "minimum": 1},
        "seed": {"type": "integer", "minimum": 0},
        "level": {"type": "number", "minimum": 0, "maximum": 1, "description": "open interval (0, 1)"},
        "mde_power": {"type": "number", "minimum": 0, "maximum": 1, "description": "open interval (0, 1)"},
        "alpha": {"type": "number", "minimum": 0, "maximum": 1, "description": "open interval (0, 1)"},
        "reps": {"type": "integer", "minimum": 1},
        "tost_margin": {"type": "number", "minimum": 0, "description": "a positive number (0 is refused)"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "test", "method", "alternative", "n", "pairs", "zeros", "test_result", "estimable"],
        "description": "Keys outside the schema subset: p_two_sided, p_greater, p_less, p (always present; each a number, or null when not estimable; p_greater and p_less are null for the permutation test), rank_biserial (MG-1919: zero_method other than pratt, and the permutation test; the rank-biserial correlation [W+ - W-] / [W+ + W-] over the non-zero differences with mid-ranks; a number, or null when W+ + W- = 0), rank_biserial_pratt (zero_method pratt; exactly one of the two keys is present).",
        "properties": {
        "schema": {"type": "string", "enum": ["mg.stats.paired/1"]},
        "test": {"type": "string", "enum": ["wilcoxon", "sign", "permutation"]},
        "method": {"type": "string", "description": "validated method id (wilcoxon_signed_rank_exact, sign_test, permutation_test)"},
        "alternative": {"type": "string"},
        "zero_method": {"type": "string"},
        "n": {"type": "integer"}, "pairs": {"type": "integer"}, "zeros": {"type": "integer"},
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
                                                "alternative", "level", "mde_power", "alpha", "newcombe_method"};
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
    // MG-1129: Newcombe 1998 paired method 8 (default, plain phi) or 10 (corrected phi); absent or 8 keeps the old bytes.
    if (p.contains("newcombe_method")) {
        if (form != "paired") return usage("newcombe_method belongs to the paired form (a, b, c, d)");
        const Json& m = p["newcombe_method"];
        if (!m.isInt() || (m.asInt() != 8 && m.asInt() != 10)) return usage("newcombe_method must be the integer 8 or 10");
    }
    const bool newcombe10 = p.contains("newcombe_method") && p["newcombe_method"].asInt() == 10;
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
            r["risk_difference"] = newcombe10 ? xstats::pairedRiskDifferenceM10(a, b, c, d, level)
                                              : xstats::pairedRiskDifference(a, b, c, d, level);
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
        "level": {"type": "number", "minimum": 0, "maximum": 1, "description": "open interval (0, 1)"},
        "mde_power": {"type": "number", "minimum": 0, "maximum": 1, "description": "open interval (0, 1); single form: binomial MDE at this power"},
        "alpha": {"type": "number", "minimum": 0, "maximum": 1, "description": "open interval (0, 1); single form: MDE level (default 0.05)"},
        "newcombe_method": {"type": "integer", "enum": [8, 10], "description": "paired form: Newcombe 1998 paired interval method, 8 (default, plain phi) or 10 (corrected phi)"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "form", "alternative", "level", "estimable", "overrides"],
        "description": "Keys outside the schema subset: p, reason (always present), estimate, wilson, clopper_pearson (single form). p is the p of the chosen alternative from the form's test (binomial, McNemar, Fisher), or null; reason is null, or why the input is not estimable (no trials; no pairs; an arm is empty); estimate is k / n or null; wilson and clopper_pearson are the stats.py [low, high] intervals, [null, null] with no trials.",
        "properties": {
        "schema": {"type": "string", "enum": ["mg.stats.proportion/1"]},
        "form": {"type": "string", "enum": ["single", "paired", "independent"]},
        "alternative": {"type": "string"},
        "level": {"type": "number"},
        "estimable": {"type": "boolean"},
        "overrides": {"type": "object", "description": "registered constants given another value: {NAME: {registered, given}}"},
        "k": {"type": "integer"}, "n": {"type": "integer"}, "p0": {"type": "number"},
        "binomial": {"type": "object", "description": "stats.py binomial_exact output"},
        "rule_of_three": {"type": "object", "description": "stats.py rule_of_three output"},
        "mde": {"type": "object", "description": "binomial MDE {value, power, alpha, p0, n, note}"},
        "a": {"type": "integer"}, "b": {"type": "integer"}, "c": {"type": "integer"}, "d": {"type": "integer"},
        "mcnemar": {"type": "object", "description": "stats.py mcnemar_exact {p, p_two_sided, p_greater, p_less, b, c, n_discordant}"},
        "odds_ratio": {"type": "object", "description": "stats.py mcnemar_odds_ratio row"},
        "k1": {"type": "integer"}, "n1": {"type": "integer"}, "k2": {"type": "integer"}, "n2": {"type": "integer"},
        "risk_difference": {"type": "object", "description": "stats.py risk_difference (independent) or paired row: paired_risk_difference (Newcombe method 8, default) or paired_risk_difference_m10 (newcombe_method 10)"},
        "fisher": {"type": "object", "description": "stats.py fisher_exact output"}}})js");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "stats", "proportion", "--params", R"({"k": 3, "n": 20})", "--json"}, 0,
                   "Wilson and Clopper-Pearson intervals, exact binomial test and rule of three of 3 in 20"},
                  {{"studio", "stats", "proportion", "--params", R"({"k": 3})", "--json"}, 2, "a count form needs all its counts"}};
    return c;
}

// ---------------------------------------------------------------- stats association (MG-901)
bool finiteNumbers(const Json& a, std::vector<double>& out) {  // x and y: finite JSON numbers, no booleans
    if (!a.isArray()) return false;
    for (const auto& v : a.asArray()) {
        if (!v.isNumber() || !std::isfinite(v.asDouble())) return false;
        out.push_back(v.asDouble());
    }
    return true;
}

bool listOfLists(const Json& a, std::vector<std::vector<double>>& out) {
    if (!a.isArray()) return false;
    for (const auto& c : a.asArray()) {
        if (!c.isArray()) return false;
        out.push_back(numbersOf(c));
    }
    return true;
}

// {metric: {song: number | bool | null}} -> MetricTable (NaN for null)
bool metricTable(const Json& t, xstats::MetricTable& out) {
    if (!t.isObject()) return false;
    for (const auto& [m, col] : t.asObject()) {
        if (!col.isObject()) return false;
        auto& oc = out[m];
        for (const auto& [song, v] : col.asObject()) {
            if (v.isNull())
                oc[song] = xstats::kNaN;
            else if (xstats::isPyNumber(v))
                oc[song] = xstats::pyNumber(v);
            else
                return false;
        }
    }
    return true;
}

bool recordsOk(const Json& r) {
    if (!r.isArray()) return false;
    for (const auto& x : r.asArray()) {
        if (!x.isObject() || !x["metric"].isString() || !(x["song"].isString() || x["song"].isInt())) return false;
        const Json& v = x["value"];
        if (!(v.isNull() || xstats::isPyNumber(v))) return false;
        for (const auto& [k, _] : x.asObject())
            if (k != "metric" && k != "song" && k != "value") return false;
    }
    return true;
}

bool stringMap(const Json& m, std::map<std::string, std::string>& out) {
    if (!m.isObject()) return false;
    for (const auto& [k, v] : m.asObject()) {
        if (!v.isString()) return false;
        out[k] = v.asString();
    }
    return true;
}

void noteOverrideD(Json& overrides, const char* name, double registered, const Json& given) {
    if (given.isNull() || given.asDouble() == registered) return;
    Json o = Json::object();
    o["registered"] = registered;
    o["given"] = given;
    overrides[name] = o;
}

Result<Json> cmdAssociation(Invocation& inv) {
    auto merged = mergeData(inv.params);
    if (!merged.ok()) return merged;
    const Json p = merged.value();
    if (!p["method"].isString()) return usage("method is required: spearman, kendall, icc, auc, cliff, kappa, cluster_mean_t, matrix or mtmm");
    const std::string method = p["method"].asString();
    static const std::map<std::string, std::set<std::string>> allowed = {
        {"spearman", {"x", "y", "pair_clusters", "interval", "resamples", "seed", "level"}},
        {"kendall", {"x", "y", "pair_clusters", "interval", "resamples", "seed", "level"}},
        {"icc", {"groups", "resamples", "seed", "level"}},
        {"auc", {"high", "low", "songs", "resamples", "seed", "level"}},
        {"cliff", {"high", "low", "songs", "resamples", "seed", "level"}},
        {"kappa", {"rater1", "rater2"}},
        {"cluster_mean_t", {"clusters", "mu"}},
        {"matrix", {"table", "records", "max_unknown", "pearson", "effective_number", "ci", "min_abs_rho", "resamples", "seed", "level"}},
        {"mtmm", {"table", "records", "traits", "methods"}}};
    const auto it = allowed.find(method);
    if (it == allowed.end()) return usage("method must be spearman, kendall, icc, auc, cliff, kappa, cluster_mean_t, matrix or mtmm");
    for (const auto& [k, v] : p.asObject())
        if (k != "method" && !it->second.count(k)) return usage("'" + k + "' is not a param of method " + method);
    if (p.contains("resamples") && !isIntIn(p["resamples"], 1)) return usage("resamples must be an integer of at least 1");
    if (p.contains("seed") && !isIntIn(p["seed"], 0)) return usage("seed must be a non-negative integer");
    if (p.contains("level") && !isUnit(p["level"])) return usage("level must be a number between 0 and 1");
    for (const char* k : {"max_unknown", "min_abs_rho"})
        if (p.contains(k) && !(p[k].isNumber() && p[k].asDouble() >= 0.0 && p[k].asDouble() <= 1.0))
            return usage(std::string(k) + " must be a number between 0 and 1");
    for (const char* k : {"interval", "pearson", "effective_number", "ci"})
        if (p.contains(k) && !p[k].isBool()) return usage(std::string(k) + " must be true or false");
    if (p.contains("mu") && !(p["mu"].isNumber() && std::isfinite(p["mu"].asDouble()))) return usage("mu must be a finite number");
    const int resamples = p.contains("resamples") ? static_cast<int>(p["resamples"].asInt()) : xstats::kBootstrapResamples;
    const auto seed = p.contains("seed") ? static_cast<std::uint64_t>(p["seed"].asInt()) : xstats::kBootstrapSeed;
    const double level = p.contains("level") ? p["level"].asDouble() : 0.95;

    Json r = Json::object();
    r["schema"] = "mg.stats.association/1";
    r["method"] = method;
    try {
        if (method == "spearman" || method == "kendall") {
            const bool kendall = method == "kendall";
            const bool xy = p.contains("x") || p.contains("y");
            if (xy == p.contains("pair_clusters")) return usage("give x and y, or pair_clusters of [x, y] pairs");
            if (xy) {
                std::vector<double> x, y;
                if (!finiteNumbers(p["x"], x) || !finiteNumbers(p["y"], y)) return usage("x and y must be lists of finite numbers");
                r["estimate"] = kendall ? xstats::kendallTauB(x, y) : xstats::spearman(x, y);
                r["n"] = static_cast<std::int64_t>(std::min(x.size(), y.size()));
                if (p["interval"].asBool()) r["row"] = xstats::correlationRow(kendall, x, y, nullptr, resamples, seed, level);
            } else {
                std::vector<std::vector<std::pair<double, double>>> cl;
                std::vector<double> x, y;
                if (!p["pair_clusters"].isArray()) return usage("pair_clusters must be a list of lists of [x, y] pairs");
                for (const auto& c : p["pair_clusters"].asArray()) {
                    if (!c.isArray()) return usage("pair_clusters must be a list of lists of [x, y] pairs");
                    cl.emplace_back();
                    for (const auto& pr : c.asArray()) {
                        std::vector<double> two;
                        if (!finiteNumbers(pr, two) || two.size() != 2) return usage("each cluster entry must be an [x, y] pair of finite numbers");
                        cl.back().emplace_back(two[0], two[1]);
                        x.push_back(two[0]);
                        y.push_back(two[1]);
                    }
                }
                r["estimate"] = kendall ? xstats::kendallTauB(x, y) : xstats::spearman(x, y);
                r["n"] = static_cast<std::int64_t>(x.size());
                r["row"] = xstats::correlationRow(kendall, x, y, &cl, resamples, seed, level);
            }
        } else if (method == "icc") {
            std::vector<std::vector<double>> groups;
            if (!listOfLists(p["groups"], groups)) return usage("groups must be a list of lists of values");
            r["row"] = xstats::icc1(groups, resamples, seed, level);
        } else if (method == "auc" || method == "cliff") {
            const bool hl = p.contains("high") || p.contains("low");
            if (hl == p.contains("songs")) return usage("give high and low, or songs");
            if (hl) {
                if (!p["high"].isArray() || !p["low"].isArray()) return usage("high and low must be lists of values");
                const auto h = numbersOf(p["high"]), lo = numbersOf(p["low"]);
                r["estimate"] = method == "auc" ? xstats::aucMannWhitney(h, lo) : xstats::cliffsDelta(h, lo);
                // MG-1877: the n of each set beside the result, counting the finite values the estimate used
                const auto finite = [](const std::vector<double>& v) {
                    return static_cast<std::int64_t>(std::count_if(v.begin(), v.end(), [](double x) { return std::isfinite(x); }));
                };
                r["n_high"] = finite(h);
                r["n_low"] = finite(lo);
            } else {
                std::vector<std::pair<std::vector<double>, std::vector<double>>> songs;
                if (!p["songs"].isArray()) return usage("songs must be a list of [high_values, low_values] pairs");
                for (const auto& s : p["songs"].asArray()) {
                    if (!s.isArray() || s.size() != 2 || !s.asArray()[0].isArray() || !s.asArray()[1].isArray())
                        return usage("songs must be a list of [high_values, low_values] pairs");
                    songs.emplace_back(numbersOf(s.asArray()[0]), numbersOf(s.asArray()[1]));
                }
                r["known_groups"] = xstats::knownGroups(songs, resamples, seed, level);
            }
        } else if (method == "kappa") {
            if (!p["rater1"].isArray() || !p["rater2"].isArray()) return usage("rater1 and rater2 must be lists");
            std::vector<Json> r1(p["rater1"].asArray().begin(), p["rater1"].asArray().end());
            std::vector<Json> r2(p["rater2"].asArray().begin(), p["rater2"].asArray().end());
            int strings = 0, ints = 0;
            for (const auto* v : {&r1, &r2})
                for (const auto& x : *v) {
                    strings += x.isString() ? 1 : 0;
                    ints += x.isInt() ? 1 : 0;
                }
            if ((strings && ints) || static_cast<std::size_t>(strings + ints) != r1.size() + r2.size())
                return usage("ratings must be all strings or all integers");
            r["kappa"] = xstats::cohenKappa(r1, r2);
        } else if (method == "cluster_mean_t") {
            std::vector<std::vector<double>> cl;
            if (!listOfLists(p["clusters"], cl)) return usage("clusters must be a list of lists of values");
            r["test"] = xstats::clusterMeanT(cl, p.contains("mu") ? p["mu"].asDouble() : 0.0);
        } else {  // matrix, mtmm
            if (p.contains("table") == p.contains("records")) return usage("give table or records");
            xstats::MetricTable table;
            if (p.contains("table")) {
                if (!metricTable(p["table"], table)) return usage("table must be {metric: {song: number or null}}");
            } else {
                if (!recordsOk(p["records"])) return usage("records must be a list of {song, metric, value}");
                table = xstats::songMeans(p["records"]);
            }
            if (method == "matrix") {
                const double maxUnknown = p.contains("max_unknown") ? p["max_unknown"].asDouble() : xstats::kMaxUnknownShare;
                const Json mat = xstats::correlationMatrix(table, maxUnknown, p["pearson"].asBool());
                r["matrix"] = mat;
                if (p["effective_number"].asBool()) {
                    std::vector<std::string> names;
                    for (const auto& m : mat["metrics"].asArray()) names.push_back(m.asString());
                    std::vector<std::vector<double>> rho;
                    for (const auto& row : mat["rho"].asArray()) {
                        rho.emplace_back();
                        for (const auto& v : row.asArray()) rho.back().push_back(v.isNumber() ? v.asDouble() : xstats::kNaN);
                    }
                    r["effective_number"] = xstats::effectiveNumber(names, rho);
                    r["linkage"] = xstats::averageLinkage(names, rho);
                    r["clusters"] = xstats::clustersAt(names, rho, p.contains("min_abs_rho") ? p["min_abs_rho"].asDouble() : xstats::kRedundantRho);
                }
                if (p["ci"].asBool()) r["effective_number_ci"] = xstats::effectiveNumberCi(table, resamples, seed, level);
            } else {
                std::map<std::string, std::string> traits, methods;
                if (!stringMap(p["traits"], traits) || !stringMap(p["methods"], methods))
                    return usage("traits and methods must be {metric: name} objects");
                r["mtmm"] = xstats::mtmm(table, traits, methods);
            }
        }
    } catch (const std::invalid_argument& e) {
        return usage(e.what());
    } catch (const std::exception& e) {
        return Result<Json>::fail("studio.stats.oracle_error", e.what());
    }
    Json overrides = Json::object();
    noteOverride(overrides, "BOOTSTRAP_RESAMPLES", xstats::kBootstrapResamples, p["resamples"]);
    noteOverride(overrides, "BOOTSTRAP_SEED", static_cast<std::int64_t>(xstats::kBootstrapSeed), p["seed"]);
    noteOverrideD(overrides, "MAX_UNKNOWN_SHARE", xstats::kMaxUnknownShare, p["max_unknown"]);
    noteOverrideD(overrides, "REDUNDANT_RHO", xstats::kRedundantRho, p["min_abs_rho"]);
    r["overrides"] = overrides;
    return r;
}

CatalogInfo associationCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {
        "data": {"type": "string", "description": "JSON object file with the same params; its keys fill the ones not given inline"},
        "method": {"type": "string", "enum": ["spearman", "kendall", "icc", "auc", "cliff", "kappa", "cluster_mean_t", "matrix", "mtmm"]},
        "x": {"type": "array", "items": {"type": "number"}}, "y": {"type": "array", "items": {"type": "number"}},
        "pair_clusters": {"type": "array", "items": {"type": "array", "items": {"type": "array", "items": {"type": "number"}}}, "description": "spearman/kendall: per cluster, a list of [x, y] pairs (stats.py clusters=)"},
        "clusters": {"type": "array", "items": {"type": "array", "items": {"type": "number"}}, "description": "cluster_mean_t: values per cluster (inline entries are numbers; a --data file may also hold null or non-numeric entries, dropped as stats.py _finite)"},
        "interval": {"type": "boolean", "description": "spearman/kendall: bootstrap row"},
        "groups": {"type": "array", "items": {"type": "array", "items": {"type": "number"}}, "description": "icc: values per cluster (inline entries are numbers; a --data file may also hold null or non-numeric entries, dropped as stats.py _finite)"},
        "high": {"type": "array", "items": {"type": "number"}, "description": "auc/cliff (inline entries are numbers; a --data file may also hold null or non-numeric entries, dropped as stats.py _finite)"},
        "low": {"type": "array", "items": {"type": "number"}, "description": "auc/cliff (inline entries are numbers; a --data file may also hold null or non-numeric entries, dropped as stats.py _finite)"},
        "songs": {"type": "array", "items": {"type": "array", "items": {"type": "array", "items": {"type": "number"}}}, "description": "auc/cliff: one [high_values, low_values] pair per song (known groups)"},
        "rater1": {"type": "array", "items": {"type": "string"}, "description": "kappa labels; integer labels are given in a --data file (all strings or all integers)"},
        "rater2": {"type": "array", "items": {"type": "string"}, "description": "kappa labels, as rater1"},
        "mu": {"type": "number"},
        "table": {"type": "object", "description": "{metric: {song: number or null}}"},
        "records": {"type": "array", "items": {"type": "object"}, "description": "[{song, metric, value}] averaged per song (stats.py song_means)"},
        "max_unknown": {"type": "number", "minimum": 0, "maximum": 1},
        "pearson": {"type": "boolean"}, "effective_number": {"type": "boolean"}, "ci": {"type": "boolean"},
        "min_abs_rho": {"type": "number", "minimum": 0, "maximum": 1},
        "traits": {"type": "object"}, "methods": {"type": "object"},
        "resamples": {"type": "integer", "minimum": 1},
        "seed": {"type": "integer", "minimum": 0},
        "level": {"type": "number", "minimum": 0, "maximum": 1, "description": "open interval (0, 1)"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "method", "overrides"],
        "description": "Keys outside the schema subset: estimate (spearman, kendall_tau_b, auc_mann_whitney or cliffs_delta value; a number, or null when undefined), linkage (stats.py average_linkage merges [members_a, members_b, height]).",
        "properties": {
        "schema": {"type": "string", "enum": ["mg.stats.association/1"]},
        "method": {"type": "string"},
        "overrides": {"type": "object", "description": "registered constants given another value: {NAME: {registered, given}}"},
        "n": {"type": "integer", "description": "number of (x, y) pairs"},
        "row": {"type": "object", "description": "stats.py spearman_row, kendall_row or icc1 row"},
        "known_groups": {"type": "object", "description": "stats.py known_groups"},
        "kappa": {"type": "object", "description": "stats.py cohen_kappa"},
        "test": {"type": "object", "description": "stats.py cluster_mean_t"},
        "matrix": {"type": "object", "description": "stats.py correlation_matrix"},
        "effective_number": {"type": "object", "description": "stats.py effective_number"},
        "clusters": {"type": "array", "items": {"type": "array", "items": {"type": "string"}}, "description": "stats.py clusters_at"},
        "effective_number_ci": {"type": "object", "description": "stats.py effective_number_ci row"},
        "mtmm": {"type": "object", "description": "stats.py mtmm"}}})js");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "stats", "association", "--params", R"({"method": "spearman", "x": [1, 2, 3, 4], "y": [2, 1, 4, 3]})", "--json"}, 0,
                   "Spearman rho of four pairs"},
                  {{"studio", "stats", "association", "--params", R"({"method": "pearsonish"})", "--json"}, 2, "an unknown method is refused"}};
    return c;
}

// ---------------------------------------------------------------- stats adjust (MG-902)
Result<Json> readJsonFile(const std::string& what, const std::string& path) {  // read only; never written
    std::ifstream in(path, std::ios::binary);
    if (!in) return Result<Json>::fail("studio.usage.data", "cannot read the " + what + " file " + path);
    std::ostringstream ss;
    ss << in.rdbuf();
    auto doc = Json::parse(ss.str());
    if (!doc.ok() || !doc.value().isObject()) return Result<Json>::fail("studio.usage.data", "the " + what + " file must hold one JSON object");
    return doc.value();
}

bool pValue(const Json& v) { return v.isNull() || (v.isNumber() && std::isfinite(v.asDouble())); }  // booleans refused
bool openUnit(const Json& v) { return v.isNumber() && v.asDouble() > 0.0 && v.asDouble() < 1.0; }

std::string registryProblem(const Json& reg) {
    if (!reg["families"].isObject()) return "the registry must hold a families object";
    for (const auto& [fid, fam] : reg["families"].asObject()) {
        const std::string at = "registry family '" + fid + "': ";
        if (!fam.isObject()) return at + "must be an object";
        if (!fam["correction"].isString()) return at + "correction must be a string";
        const std::string kind = fam["kind"].isString() ? fam["kind"].asString() : "";
        if (kind == "confirmatory") {
            if (!fam["members"].isArray()) return at + "members must be a list of strings";
            for (const auto& m : fam["members"].asArray())
                if (!m.isString()) return at + "members must be a list of strings";
            if (fam.contains("alpha") && !openUnit(fam["alpha"])) return at + "alpha must be a number between 0 and 1";
        } else if (kind == "exploratory") {
            if (!fam["member_prefix"].isString()) return at + "member_prefix must be a string";
            if (fam.contains("q") && !openUnit(fam["q"])) return at + "q must be a number between 0 and 1";
        } else {
            return at + "kind must be confirmatory or exploratory";
        }
    }
    return "";
}

Result<Json> cmdAdjust(Invocation& inv) {
    auto merged = mergeData(inv.params);
    if (!merged.ok()) return merged;
    const Json p = merged.value();
    const bool registryForm = p.contains("registry");
    const std::set<std::string> allowed = registryForm ? std::set<std::string>{"registry", "p_file", "p_map"}
                                                       : std::set<std::string>{"correction", "p", "ids", "alpha", "q"};
    for (const auto& [k, v] : p.asObject())
        if (!allowed.count(k))
            return usage("'" + k + "' is not a param of the " + std::string(registryForm ? "registry" : "list") +
                         " form (registry form: registry, p_file or p_map; list form: correction, p, ids, alpha, q)");
    if (registryForm && p.contains("p_file") == p.contains("p_map")) return usage("give exactly one of p_file or p_map with registry");
    if (!registryForm && !p.contains("p")) return usage("p is required: a list of raw p values with correction (or give registry)");
    Json r = Json::object();
    r["schema"] = "mg.stats.adjust/1";
    try {
        if (registryForm) {
            if (!p["registry"].isString()) return usage("registry must be a file path");
            auto reg = readJsonFile("registry", p["registry"].asString());
            if (!reg.ok()) return reg;
            const std::string problem = registryProblem(reg.value());
            if (!problem.empty()) return usage(problem);
            Json raw;
            if (p.contains("p_file")) {
                if (!p["p_file"].isString()) return usage("p_file must be a file path");
                auto f = readJsonFile("p_file", p["p_file"].asString());
                if (!f.ok()) return f;
                raw = f.value();
                if (!raw.isObject()) return usage("the p_file must hold one JSON object {key: number or null}");
            } else if (p["p_map"].isObject()) {
                raw = p["p_map"];
            } else {
                return usage("p_map must be an object {key: number or null}");
            }
            for (const auto& [k, v] : raw.asObject())
                if (!pValue(v)) return usage("p value of '" + k + "' must be a number or null");
            r["form"] = "registry";
            r["families"] = xstats::adjustFamilies(reg.value(), raw);
        } else {
            if (!p["correction"].isString() || (p["correction"].asString() != "holm" && p["correction"].asString() != "bh"))
                return usage("correction must be holm or bh (or give registry)");
            const bool isHolm = p["correction"].asString() == "holm";
            if (p.contains(isHolm ? "q" : "alpha")) return usage(isHolm ? "q is a param of bh, not holm" : "alpha is a param of holm, not bh");
            const char* levelKey = isHolm ? "alpha" : "q";
            if (p.contains(levelKey) && !openUnit(p[levelKey])) return usage(std::string(levelKey) + " must be a number between 0 and 1");
            if (!p["p"].isArray()) return usage("p must be a list of numbers or null with correction");
            const auto& ps = p["p"].asArray();
            if (p.contains("ids")) {
                if (!p["ids"].isArray() || p["ids"].size() != ps.size()) return usage("ids must be a list of strings as long as p");
                for (const auto& id : p["ids"].asArray())
                    if (!id.isString()) return usage("ids must be a list of strings as long as p");
            }
            std::vector<xstats::PCell> cells;
            for (std::size_t i = 0; i < ps.size(); ++i) {
                if (!pValue(ps[i])) return usage("p[" + std::to_string(i) + "] must be a number or null");
                const Json id = p.contains("ids") ? p["ids"].asArray()[i] : Json(static_cast<std::int64_t>(i));
                cells.emplace_back(id, ps[i].isNull() ? std::nullopt : std::optional<double>(xstats::pyNumber(ps[i])));
            }
            const double level = p.contains(levelKey) ? p[levelKey].asDouble() : 0.05;
            r["form"] = "list";
            r["rows"] = isHolm ? xstats::holm(cells, level) : xstats::bh(cells, level);
        }
    } catch (const std::exception& e) {
        return Result<Json>::fail("studio.stats.oracle_error", e.what());
    }
    return r;
}

CatalogInfo adjustCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {
        "data": {"type": "string", "description": "JSON object file with the same params; its keys fill the ones not given inline"},
        "registry": {"type": "string", "description": "multiplicity registry file (read, never written); registry form"},
        "p_file": {"type": "string", "description": "registry form: JSON file {key: number or null} of raw p values (read only)"},
        "p_map": {"type": "object", "description": "registry form: raw p values inline {key: number or null}"},
        "p": {"type": "array", "items": {"type": "number"}, "description": "list form: raw p values (null marks a test not run; give null entries in a --data file)"},
        "correction": {"type": "string", "enum": ["holm", "bh"], "description": "list form"},
        "ids": {"type": "array", "items": {"type": "string"}, "description": "list form row ids (default: integer index)"},
        "alpha": {"type": "number", "minimum": 0, "maximum": 1, "description": "open interval (0, 1); holm, default 0.05"},
        "q": {"type": "number", "minimum": 0, "maximum": 1, "description": "open interval (0, 1); bh, default 0.05"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "form"], "properties": {
        "schema": {"type": "string", "enum": ["mg.stats.adjust/1"]},
        "form": {"type": "string", "enum": ["registry", "list"]},
        "families": {"type": "object", "description": "stats.py adjust_families: {family: {kind, correction, rows}}"},
        "rows": {"type": "array", "items": {"type": "object"}, "description": "stats.py holm or bh rows: {id, p, run, adjusted_p, rejected}"}}})js");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "stats", "adjust", "--params", R"({"correction": "holm", "p": [0.01, 0.04, 0.03]})", "--json"}, 0,
                   "Holm over three p values"},
                  {{"studio", "stats", "adjust", "--params", R"({"correction": "bonferroni", "p": [0.1]})", "--json"}, 2,
                   "an unknown correction is refused"}};
    return c;
}

// ---------------------------------------------------------------- stats bootstrap (MG-902)
Result<Json> cmdBootstrap(Invocation& inv) {
    auto merged = mergeData(inv.params);
    if (!merged.ok()) return merged;
    const Json p = merged.value();
    static const std::set<std::string> allowed = {"method", "units", "clusters", "statistic", "effect", "resamples", "seed", "level"};
    for (const auto& [k, v] : p.asObject())
        if (!allowed.count(k)) return usage("'" + k + "' is not a param of stats bootstrap");
    const std::string method = p["method"].isString() ? p["method"].asString() : "";
    if (method != "percentile" && method != "cluster" && method != "bca") return usage("method must be percentile, cluster or bca");
    const std::string statistic = p.contains("statistic") ? (p["statistic"].isString() ? p["statistic"].asString() : "?") : "mean";
    if (statistic != "mean" && statistic != "median") return usage("statistic must be mean or median");
    if (p.contains("effect") && !p["effect"].isString()) return usage("effect must be a string");
    if (p.contains("resamples") && !isIntIn(p["resamples"], 1)) return usage("resamples must be an integer of at least 1");
    if (p.contains("seed") && !isIntIn(p["seed"], 0)) return usage("seed must be a non-negative integer");
    if (p.contains("level") && !isUnit(p["level"])) return usage("level must be a number between 0 and 1");
    const bool hasUnits = p.contains("units"), hasClusters = p.contains("clusters");
    if (hasUnits == hasClusters) return usage("give units or clusters");
    if (method == "percentile" && !hasUnits) return usage("percentile takes units");
    if (method == "cluster" && !hasClusters) return usage("cluster takes clusters");
    std::vector<double> units;
    std::vector<std::vector<double>> clusters;
    if (hasUnits && !finiteNumbers(p["units"], units)) return usage("units must be a list of finite numbers");
    if (hasClusters) {
        if (!p["clusters"].isArray()) return usage("clusters must be a list of lists of finite numbers");
        for (const auto& c : p["clusters"].asArray()) {
            clusters.emplace_back();
            if (!finiteNumbers(c, clusters.back())) return usage("clusters must be a list of lists of finite numbers");
        }
    }
    const int resamples = p.contains("resamples") ? static_cast<int>(p["resamples"].asInt()) : xstats::kBootstrapResamples;
    const auto seed = p.contains("seed") ? static_cast<std::uint64_t>(p["seed"].asInt()) : xstats::kBootstrapSeed;
    const double level = p.contains("level") ? p["level"].asDouble() : 0.95;
    const std::string effect = p.contains("effect") ? p["effect"].asString() : "statistic";
    const xstats::Statistic stat = statistic == "mean" ? xstats::Statistic([](const std::vector<double>& v) { return xstats::mean(v); })
                                                       : xstats::Statistic([](const std::vector<double>& v) { return xstats::median(v); });
    Json r = Json::object();
    r["schema"] = "mg.stats.bootstrap/1";
    r["method"] = method;
    r["statistic"] = statistic;
    try {
        if (method == "percentile")
            r["row"] = xstats::percentileBootstrapCi(units, stat, resamples, seed, level, effect);
        else if (method == "cluster")
            r["row"] = xstats::clusterBootstrapCi(clusters, stat, resamples, seed, level, effect);
        else
            r["row"] = xstats::bcaCi(units, stat, resamples, seed, level, hasClusters ? &clusters : nullptr, effect);
    } catch (const std::exception& e) {
        return Result<Json>::fail("studio.stats.oracle_error", e.what());
    }
    Json overrides = Json::object();
    noteOverride(overrides, "BOOTSTRAP_RESAMPLES", xstats::kBootstrapResamples, p["resamples"]);
    noteOverride(overrides, "BOOTSTRAP_SEED", static_cast<std::int64_t>(xstats::kBootstrapSeed), p["seed"]);
    r["overrides"] = overrides;
    return r;
}

CatalogInfo bootstrapCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {
        "data": {"type": "string", "description": "JSON object file with the same params; its keys fill the ones not given inline"},
        "method": {"type": "string", "enum": ["percentile", "cluster", "bca"]},
        "units": {"type": "array", "items": {"type": "number"}, "description": "percentile, bca"},
        "clusters": {"type": "array", "items": {"type": "array", "items": {"type": "number"}}, "description": "cluster, bca"},
        "statistic": {"type": "string", "enum": ["mean", "median"]},
        "effect": {"type": "string", "description": "row label, default statistic"},
        "resamples": {"type": "integer", "minimum": 1},
        "seed": {"type": "integer", "minimum": 0},
        "level": {"type": "number", "minimum": 0, "maximum": 1, "description": "open interval (0, 1)"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "method", "statistic", "row", "overrides"], "properties": {
        "schema": {"type": "string", "enum": ["mg.stats.bootstrap/1"]},
        "method": {"type": "string"},
        "statistic": {"type": "string"},
        "row": {"type": "object", "description": "stats.py percentile_bootstrap_ci, cluster_bootstrap_ci or bca_ci row"},
        "overrides": {"type": "object", "description": "registered constants given another value: {NAME: {registered, given}}"}}})js");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "stats", "bootstrap", "--params", R"({"method": "percentile", "units": [1, 2, 3, 4]})", "--resamples", "200", "--json"}, 0,
                   "percentile interval of the mean over 200 resamples"},
                  {{"studio", "stats", "bootstrap", "--params", R"({"method": "percentile", "clusters": [[1]]})", "--json"}, 2,
                   "percentile takes units"}};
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
    CommandRow as{"stats association",
                  "Spearman, Kendall, ICC(1), AUC, Cliff's delta, kappa, cluster mean t, correlation matrix, effective number and MTMM equal to stats.py (no song needed)",
                  nullptr, false, {0, 1, 2}, cmdAssociation};
    as.catalog = associationCatalog();
    as.songOptional = true;
    r.add(std::move(as));
    CommandRow ad{"stats adjust", "Holm per confirmatory family and BH per exploratory family of a multiplicity registry, or Holm/BH over a p list, equal to stats.py (no song needed)",
                  nullptr, false, {0, 1, 2}, cmdAdjust};
    ad.catalog = adjustCatalog();
    ad.songOptional = true;
    r.add(std::move(ad));
    CommandRow bs{"stats bootstrap", "Percentile, cluster and BCa bootstrap intervals of the mean or median equal to stats.py (no song needed)",
                  nullptr, false, {0, 1, 2}, cmdBootstrap};
    bs.catalog = bootstrapCatalog();
    bs.songOptional = true;
    r.add(std::move(bs));
    addStatsPowerCommand(r);       // MG-903 (studio_stats_power.cpp)
    addStatsMultiverseCommand(r);  // MG-904 (studio_stats_multiverse.cpp)
    addStatsValidateCommand(r);    // MG-905 (studio_stats_validate.cpp)
}

}  // namespace mg::studio
