// mg_oracle_stats_methods (MG-1047, R8F33; MG-1048; MG-1083j; MG-1083k): independent statistics oracle. Standard C++20 only; it links no product
// library, includes no product header and reads only the files named on its command line (PROTOCOL.md).
//
//   mg_oracle_stats_methods <method> --in CASES.json [--plant P] [bootstrap options]
//   mg_oracle_stats_methods <method> --check GOLDENS.json [--plant P] [bootstrap options]
//   mg_oracle_stats_methods <method> --mc-reference MG721_REFERENCE.json --mc-seed S --mc-stream T --mc-resamples B
//   mg_oracle_stats_methods --parity ROWS.json        (MG-1048 three-way parity rows, written by ThreeWayParity.cmake)
//   mg_oracle_stats_methods --pcg32 SEED STREAM COUNT (PCG32 output words, for the O'Neill 2014 demo vector)
//   mg_oracle_stats_methods --list
// Plants (test-only): ties-ordinal (MG-1047), holm-step, index-off-by-one (MG-1048). Bootstrap options (MG-1048):
// --indices FILE (exact mode) or --mc-seed S --mc-stream T --mc-resamples B (Monte Carlo), --export-indices FILE.
//
// Exit codes: 0 ok, 1 check mismatch or internal error, 2 usage, 3 input/output, 5 validation (refused input).
#include "../metric_family/json.h"
#include "adjust.h"
#include "association.h"
#include "bca.h"
#include "bootstrap.h"
#include "effects.h"
#include "icc.h"
#include "normal.h"
#include "out.h"
#include "paired.h"
#include "pcg32.h"
#include "permutation.h"
#include "proportion.h"
#include "sizing.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace {

using oracle::JValue;
using sm::Refusal;
using sm::Result;

struct Options {
    bool tiesOrdinal = false;
    bool holmStep = false;
    bool indexOffByOne = false;
    std::string caseDir;        // directory of the case file; `indices` arguments are relative to it
    std::string indicesCli;     // --indices
    bool mcCli = false;         // --mc-seed/--mc-stream/--mc-resamples given
    sm::McSettings mc;
    std::string exportIndices;  // --export-indices (Monte Carlo mode writes its draws here)
};

// ---- argument readers (refusals name the field)

const JValue* member(const JValue& args, const std::string& key) {
    if (args.kind != JValue::Kind::Object) return nullptr;
    for (const auto& [k, v] : args.obj)
        if (k == key) return &v;
    return nullptr;
}

double number(const JValue& v, const std::string& field) {
    if (v.kind != JValue::Kind::Number) throw Refusal(field, "not a number");
    if (!std::isfinite(v.num)) throw Refusal(field, "not finite");
    return v.num;
}

double numberArg(const JValue& args, const std::string& key, double fallback, bool required) {
    const JValue* v = member(args, key);
    if (v == nullptr || v->isNull()) {
        if (required) throw Refusal(key, "missing");
        return fallback;
    }
    return number(*v, key);
}

std::int64_t countArg(const JValue& args, const std::string& key) {
    const double x = numberArg(args, key, 0.0, true);
    if (x != std::floor(x)) throw Refusal(key, "not an integer");
    if (x < 0.0) throw Refusal(key, "negative");
    if (x > 1e9) throw Refusal(key, "too large");
    return static_cast<std::int64_t>(x);
}

std::vector<double> diffsArg(const JValue& args) {
    const JValue* v = member(args, "diffs");
    if (v == nullptr) throw Refusal("diffs", "missing");
    if (v->kind != JValue::Kind::Array) throw Refusal("diffs", "not an array");
    std::vector<double> out;
    for (std::size_t i = 0; i < v->arr.size(); ++i) out.push_back(number(v->arr[i], "diffs[" + std::to_string(i) + "]"));
    return out;
}

std::string textArg(const JValue& args, const std::string& key, const std::string& fallback) {
    const JValue* v = member(args, key);
    if (v == nullptr || v->isNull()) return fallback;
    if (v->kind != JValue::Kind::String) throw Refusal(key, "not a string");
    return v->str;
}

double levelArg(const JValue& args) {
    const double level = numberArg(args, "level", 0.95, false);
    if (!(level > 0.0 && level < 1.0)) throw Refusal("level", "outside (0, 1)");
    return level;
}

void kWithinN(std::int64_t k, std::int64_t n, const std::string& kName) {
    if (k > n) throw Refusal(kName, "greater than n");
}

// ---- MG-1048 argument readers

std::vector<double> numberList(const JValue& args, const std::string& key) {
    const JValue* v = member(args, key);
    if (v == nullptr) throw Refusal(key, "missing");
    if (v->kind != JValue::Kind::Array) throw Refusal(key, "not an array");
    std::vector<double> out;
    for (std::size_t i = 0; i < v->arr.size(); ++i) out.push_back(number(v->arr[i], key + "[" + std::to_string(i) + "]"));
    return out;
}

std::vector<double> pArg(const JValue& args) {
    const std::vector<double> p = numberList(args, "p");
    if (p.empty()) throw Refusal("p", "empty family");
    for (std::size_t i = 0; i < p.size(); ++i)
        if (!(p[i] >= 0.0 && p[i] <= 1.0)) throw Refusal("p[" + std::to_string(i) + "]", "outside [0, 1]");
    return p;
}

double unitLevel(const JValue& args, const std::string& key, double fallback) {
    const double v = numberArg(args, key, fallback, false);
    if (!(v > 0.0 && v < 1.0)) throw Refusal(key, "outside (0, 1)");
    return v;
}

std::vector<std::vector<double>> groupsArg(const JValue& args, const std::string& key) {
    const JValue* v = member(args, key);
    if (v == nullptr) throw Refusal(key, "missing");
    if (v->kind != JValue::Kind::Array) throw Refusal(key, "not an array");
    std::vector<std::vector<double>> out;
    for (std::size_t i = 0; i < v->arr.size(); ++i) {
        const std::string name = key + "[" + std::to_string(i) + "]";
        const JValue& g = v->arr[i];
        if (g.kind != JValue::Kind::Array) throw Refusal(name, "not an array");
        if (g.arr.empty()) throw Refusal(name, "empty");
        std::vector<double> row;
        for (std::size_t j = 0; j < g.arr.size(); ++j) row.push_back(number(g.arr[j], name + "[" + std::to_string(j) + "]"));
        out.push_back(std::move(row));
    }
    if (out.empty()) throw Refusal(key, "empty");
    return out;
}

// Bootstrap mode: exact (an index file: --indices, else the case's `indices` relative to the case file) or Monte Carlo
// (--mc-*, else the case's `mc` object {seed, stream, resamples}).
struct BootMode {
    bool exact = false;
    std::string path;
    sm::McSettings mc;
};

std::uint64_t u64Arg(const JValue& obj, const std::string& key, const std::string& field) {
    const JValue* v = member(obj, key);
    if (v == nullptr || v->kind != JValue::Kind::Number) throw Refusal(field, "missing or not a number");
    if (v->num != std::floor(v->num) || v->num < 0.0 || v->num > 9.0e15) throw Refusal(field, "not a count");
    return static_cast<std::uint64_t>(v->num);
}

void checkResamples(std::size_t b) {
    if (b < 1 || b > 2000000) throw Refusal("mc.resamples", "outside 1..2000000");
}

BootMode bootMode(const JValue& args, const Options& opt) {
    BootMode m;
    if (!opt.indicesCli.empty()) {
        m.exact = true;
        m.path = opt.indicesCli;
        return m;
    }
    if (opt.mcCli) {
        m.mc = opt.mc;
        checkResamples(m.mc.resamples);
        return m;
    }
    if (const JValue* ix = member(args, "indices")) {
        if (ix->kind != JValue::Kind::String || ix->str.empty()) throw Refusal("indices", "not a file name");
        m.exact = true;
        m.path = (std::filesystem::path(opt.caseDir) / ix->str).string();
        return m;
    }
    if (const JValue* mc = member(args, "mc")) {
        if (mc->kind != JValue::Kind::Object) throw Refusal("mc", "not an object");
        m.mc.seed = u64Arg(*mc, "seed", "mc.seed");
        m.mc.stream = u64Arg(*mc, "stream", "mc.stream");
        m.mc.resamples = static_cast<std::size_t>(u64Arg(*mc, "resamples", "mc.resamples"));
        checkResamples(m.mc.resamples);
        return m;
    }
    throw Refusal("indices", "neither an index matrix nor Monte Carlo settings given");
}

std::vector<double> bootUnitMeans(const std::vector<double>& units, const JValue& args, const Options& opt) {
    const BootMode mode = bootMode(args, opt);
    sm::UnitMatrix m = mode.exact ? sm::readUnitIndices(mode.path, units.size(), opt.indexOffByOne)
                                  : sm::drawUnits(units.size(), mode.mc);
    if (!mode.exact && !opt.exportIndices.empty()) sm::writeUnitIndices(opt.exportIndices, m);
    return sm::unitMeans(units, m);
}

std::vector<double> bootClusterMeans(const std::vector<std::vector<double>>& clusters, const JValue& args,
                                     const Options& opt) {
    std::vector<std::size_t> sizes;
    for (const auto& c : clusters) sizes.push_back(c.size());
    const BootMode mode = bootMode(args, opt);
    sm::ClusterMatrix m = mode.exact ? sm::readClusterIndices(mode.path, sizes, opt.indexOffByOne)
                                     : sm::drawClusters(sizes, mode.mc);
    if (!mode.exact && !opt.exportIndices.empty()) sm::writeClusterIndices(opt.exportIndices, m);
    return sm::clusterMeans(clusters, m);
}

std::vector<double> unitsArg(const JValue& args, const std::string& key) {
    std::vector<double> u = numberList(args, key);
    if (u.empty()) throw Refusal(key, "empty");
    return u;
}

double pooledMean(const std::vector<std::vector<double>>& clusters) {
    double s = 0.0;
    std::size_t n = 0;
    for (const auto& c : clusters)
        for (double x : c) {
            s += x;
            ++n;
        }
    return s / static_cast<double>(n);
}

// ---- MG-1083j argument readers

std::vector<std::string> textList(const JValue& args, const std::string& key) {
    const JValue* v = member(args, key);
    if (v == nullptr) throw Refusal(key, "missing");
    if (v->kind != JValue::Kind::Array) throw Refusal(key, "not an array");
    std::vector<std::string> out;
    for (std::size_t i = 0; i < v->arr.size(); ++i) {
        if (v->arr[i].kind != JValue::Kind::String) throw Refusal(key + "[" + std::to_string(i) + "]", "not a string");
        out.push_back(v->arr[i].str);
    }
    return out;
}

double iccArg(const JValue& args) {
    const double icc = numberArg(args, "icc", 0.3, false);
    if (!(icc >= -1.0 && icc <= 1.0)) throw Refusal("icc", "outside [-1, 1]");
    return icc;
}

double clusterSizeArg(const JValue& args, bool required) {
    const double m = numberArg(args, "cluster_size", 1.0, required);
    if (!(m >= 1.0)) throw Refusal("cluster_size", "below 1");
    return m;
}

// ---- MG-1083k argument readers

double probabilityArg(const JValue& args, const std::string& key, bool required) {
    const double p = numberArg(args, key, 0.0, required);
    if (!(p >= 0.0 && p <= 1.0)) throw Refusal(key, "outside [0, 1]");
    return p;
}

double planningN(const JValue& args, const std::string& key) {
    const double n = numberArg(args, key, 0.0, true);
    if (n != std::floor(n) || n < 1.0) throw Refusal(key, "not an integer of at least 1");
    return n;
}

double zArg(const JValue& args) {
    const double z = numberArg(args, "z", sm::kZ975, false);
    if (!(z > 0.0)) throw Refusal("z", "not positive");
    return z;
}

// songs: one [high_values, low_values] pair per song.
void songsArg(const JValue& args, std::vector<std::vector<double>>& high, std::vector<std::vector<double>>& low) {
    const JValue* v = member(args, "songs");
    if (v == nullptr) throw Refusal("songs", "missing");
    if (v->kind != JValue::Kind::Array) throw Refusal("songs", "not an array");
    if (v->arr.empty()) throw Refusal("songs", "empty");
    for (std::size_t i = 0; i < v->arr.size(); ++i) {
        const std::string name = "songs[" + std::to_string(i) + "]";
        const JValue& s = v->arr[i];
        if (s.kind != JValue::Kind::Array || s.arr.size() != 2) throw Refusal(name, "not a [high, low] pair");
        std::vector<double> side[2];
        for (int k = 0; k < 2; ++k) {
            const std::string sname = name + "[" + std::to_string(k) + "]";
            if (s.arr[k].kind != JValue::Kind::Array) throw Refusal(sname, "not an array");
            for (std::size_t j = 0; j < s.arr[k].arr.size(); ++j)
                side[k].push_back(number(s.arr[k].arr[j], sname + "[" + std::to_string(j) + "]"));
        }
        high.push_back(side[0]);
        low.push_back(side[1]);
    }
}

// ---- methods

using Method = std::function<Result(const JValue& args, const Options& opt)>;

const std::vector<std::pair<std::string, Method>>& methods() {
    static const std::vector<std::pair<std::string, Method>> table = {
        {"wilcoxon_signed_rank_exact",
         [](const JValue& a, const Options& o) {
             const std::vector<double> d = diffsArg(a);
             const std::string zm = textArg(a, "zero_method", "wilcox");
             if (zm != "wilcox" && zm != "pratt") throw Refusal("zero_method", "not wilcox or pratt");
             const std::string alg = textArg(a, "algorithm", "auto");
             if (alg != "auto" && alg != "polynomial") throw Refusal("algorithm", "not auto or polynomial");
             return sm::wilcoxonSignedRankExact(d, zm == "pratt" ? sm::ZeroRule::Pratt : sm::ZeroRule::Wilcox,
                                                alg == "polynomial" ? sm::WilcoxonAlgorithm::Polynomial
                                                                    : sm::WilcoxonAlgorithm::Auto,
                                                o.tiesOrdinal);
         }},
        {"rank_biserial",  // MG-1919
         [](const JValue& a, const Options&) {
             const std::string zm = textArg(a, "zero_method", "wilcox");
             if (zm != "wilcox" && zm != "pratt") throw Refusal("zero_method", "not wilcox or pratt");
             return sm::rankBiserial(diffsArg(a), zm == "pratt" ? sm::ZeroRule::Pratt : sm::ZeroRule::Wilcox);
         }},
        {"sign_test", [](const JValue& a, const Options&) { return sm::signTest(diffsArg(a)); }},
        {"hodges_lehmann", [](const JValue& a, const Options&) { return sm::hodgesLehmann(diffsArg(a)); }},
        {"hodges_lehmann_ci",
         [](const JValue& a, const Options&) {
             const std::vector<double> d = diffsArg(a);
             if (numberArg(a, "level", 0.95, false) != 0.95) throw Refusal("level", "only 0.95 is supported");
             return sm::hodgesLehmannCi(d);
         }},
        {"wilson_ci",
         [](const JValue& a, const Options&) {
             const std::int64_t k = countArg(a, "k"), n = countArg(a, "n");
             kWithinN(k, n, "k");
             const double z = numberArg(a, "z", sm::kZ975, false);
             if (!(z > 0.0)) throw Refusal("z", "not positive");
             return sm::wilsonCi(k, n, z);
         }},
        {"clopper_pearson_ci",
         [](const JValue& a, const Options&) {
             const std::int64_t k = countArg(a, "k"), n = countArg(a, "n");
             kWithinN(k, n, "k");
             return sm::clopperPearsonCi(k, n, levelArg(a));
         }},
        {"rule_of_three",
         [](const JValue& a, const Options&) {
             const std::int64_t events = countArg(a, "events"), n = countArg(a, "n");
             if (events != 0) throw Refusal("events", "the rule of three applies to zero events");
             return sm::ruleOfThree(n);
         }},
        {"exact_binomial",
         [](const JValue& a, const Options&) {
             const std::int64_t k = countArg(a, "k"), n = countArg(a, "n");
             kWithinN(k, n, "k");
             const double p0 = numberArg(a, "p0", 0.5, false);
             if (!(p0 >= 0.0 && p0 <= 1.0)) throw Refusal("p0", "outside [0, 1]");
             return sm::exactBinomial(k, n, p0);
         }},
        {"exact_mcnemar",
         [](const JValue& a, const Options&) {
             const std::int64_t b = countArg(a, "b"), c = countArg(a, "c");
             const std::string alt = textArg(a, "alternative", "two-sided");
             if (alt != "two-sided" && alt != "greater" && alt != "less")
                 throw Refusal("alternative", "not two-sided, greater or less");
             return sm::exactMcnemar(b, c, alt);
         }},
        {"fisher_exact",
         [](const JValue& a, const Options&) {
             const std::int64_t x = countArg(a, "a"), b = countArg(a, "b"), c = countArg(a, "c"), d = countArg(a, "d");
             return sm::fisherExact(x, b, c, d);
         }},
        {"newcombe_paired_score",
         [](const JValue& a, const Options&) {
             const std::int64_t x = countArg(a, "a"), b = countArg(a, "b"), c = countArg(a, "c"), d = countArg(a, "d");
             return sm::newcombePairedScore(x, b, c, d);
         }},
        // MG-1129: method 8 (plain phi), the product's paired_risk_difference; newcombe_paired_score is method 10
        {"newcombe_paired_score_m8",
         [](const JValue& a, const Options&) {
             const std::int64_t x = countArg(a, "a"), b = countArg(a, "b"), c = countArg(a, "c"), d = countArg(a, "d");
             return sm::newcombePairedScoreM8(x, b, c, d);
         }},
        // MG-1048
        {"holm",
         [](const JValue& a, const Options& o) { return sm::holm(pArg(a), unitLevel(a, "alpha", 0.05), o.holmStep); }},
        {"bh_fdr", [](const JValue& a, const Options&) { return sm::bhFdr(pArg(a), unitLevel(a, "q", 0.05)); }},
        {"percentile_bootstrap_ci",
         [](const JValue& a, const Options& o) {
             const std::vector<double> u = unitsArg(a, "units");
             const double level = levelArg(a);
             return sm::percentileInterval(sm::meanOf(u), bootUnitMeans(u, a, o), level);
         }},
        {"cluster_bootstrap_ci",
         [](const JValue& a, const Options& o) {
             const std::vector<std::vector<double>> c = groupsArg(a, "clusters");
             const double level = levelArg(a);
             sm::Result r = sm::percentileInterval(pooledMean(c), bootClusterMeans(c, a, o), level);
             r["clusters"] = sm::integer(static_cast<std::int64_t>(c.size()));
             return r;
         }},
        {"bca_ci",
         [](const JValue& a, const Options& o) {
             const std::vector<double> d = unitsArg(a, "diffs");
             const double level = levelArg(a);
             return sm::bcaCi(d, bootUnitMeans(d, a, o), level);
         }},
        {"icc_oneway",
         [](const JValue& a, const Options&) {
             const std::vector<std::vector<double>> g = groupsArg(a, "groups");
             if (g.size() < 2) throw Refusal("groups", "fewer than 2 groups");
             std::size_t n = 0;
             for (const auto& x : g) n += x.size();
             if (n == g.size()) throw Refusal("groups", "N equals k (no within-group variation can be estimated)");
             return sm::iccOneway(g);
         }},
        // MG-1083j
        {"spearman",
         [](const JValue& a, const Options&) {
             const std::vector<double> x = numberList(a, "x"), y = numberList(a, "y");
             if (x.size() != y.size()) throw Refusal("y", "length differs from x");
             if (x.size() < 2) throw Refusal("x", "fewer than 2 pairs");
             return sm::spearman(x, y);
         }},
        {"mann_whitney_auc",
         [](const JValue& a, const Options&) { return sm::mannWhitneyAuc(numberList(a, "high"), numberList(a, "low")); }},
        {"cliffs_delta",
         [](const JValue& a, const Options&) { return sm::cliffsDelta(numberList(a, "high"), numberList(a, "low")); }},
        {"cluster_mean_t",
         [](const JValue& a, const Options&) {
             return sm::clusterMeanT(groupsArg(a, "clusters"), numberArg(a, "mu", 0.0, false));
         }},
        {"cohen_kappa",
         [](const JValue& a, const Options&) {
             const std::vector<std::string> r1 = textList(a, "rater1"), r2 = textList(a, "rater2");
             if (r1.size() != r2.size()) throw Refusal("rater2", "length differs from rater1");
             if (r1.empty()) throw Refusal("rater1", "empty");
             return sm::cohenKappa(r1, r2);
         }},
        {"mcnemar_odds_ratio",
         [](const JValue& a, const Options&) {
             const std::int64_t b = countArg(a, "b"), c = countArg(a, "c");
             return sm::mcnemarOddsRatio(b, c, levelArg(a));
         }},
        {"newcombe_unpaired_score",
         [](const JValue& a, const Options&) {
             const std::int64_t k1 = countArg(a, "k1"), n1 = countArg(a, "n1"), k2 = countArg(a, "k2"),
                                n2 = countArg(a, "n2");
             kWithinN(k1, n1, "k1");
             kWithinN(k2, n2, "k2");
             return sm::newcombeUnpairedScore(k1, n1, k2, n2, levelArg(a));
         }},
        {"design_effect",
         [](const JValue& a, const Options&) { return sm::designEffect(clusterSizeArg(a, true), iccArg(a)); }},
        {"effective_n",
         [](const JValue& a, const Options&) {
             const double units = numberArg(a, "units", 0.0, true);
             if (units < 0.0) throw Refusal("units", "negative");
             return sm::effectiveN(units, clusterSizeArg(a, false), iccArg(a));
         }},
        // MG-1083k
        {"permutation_test_exact",
         [](const JValue& a, const Options&) {
             const std::vector<double> d = diffsArg(a);
             if (d.empty()) throw Refusal("diffs", "empty");
             std::size_t m = 0;
             for (double x : d) m += x != 0.0 ? 1 : 0;
             if (m > 20) throw Refusal("diffs", "more than 20 non-zero differences (exact enumeration only)");
             return sm::permutationTestExact(d);
         }},
        {"power_mcnemar",
         [](const JValue& a, const Options&) {
             const double n = planningN(a, "n");
             if (n > 200) throw Refusal("n", "above 200");
             const double pb = probabilityArg(a, "p_b", true), pc = probabilityArg(a, "p_c", true);
             if (pb + pc > 1.0) throw Refusal("p_c", "p_b + p_c above 1");
             const std::string alt = textArg(a, "alternative", "greater");
             if (alt != "two-sided" && alt != "greater" && alt != "less")
                 throw Refusal("alternative", "not two-sided, greater or less");
             return sm::powerMcnemar(static_cast<std::int64_t>(n), pb, pc, unitLevel(a, "alpha", 0.05), alt);
         }},
        {"known_groups_estimate",
         [](const JValue& a, const Options&) {
             std::vector<std::vector<double>> high, low;
             songsArg(a, high, low);
             return sm::knownGroupsEstimate(high, low);
         }},
        {"wilson_halfwidth",
         [](const JValue& a, const Options&) {
             const double n = planningN(a, "n");
             return sm::wilsonHalfwidth(n, probabilityArg(a, "p", true), zArg(a));
         }},
        {"newcombe_halfwidth",
         [](const JValue& a, const Options&) {
             const double n1 = planningN(a, "n1");
             const double p1 = probabilityArg(a, "p1", true);
             const double n2 = planningN(a, "n2");
             const double p2 = probabilityArg(a, "p2", true);
             return sm::newcombeHalfwidth(n1, p1, n2, p2, zArg(a));
         }},
        {"spearman_halfwidth",
         [](const JValue& a, const Options&) {
             const double n = planningN(a, "n");
             const double rho = numberArg(a, "rho", 0.0, true);
             if (!(rho >= -1.0 && rho <= 1.0)) throw Refusal("rho", "outside [-1, 1]");
             const double level = levelArg(a);
             const double z = level == 0.95 ? sm::kZ975 : sm::phiInv(1.0 - (1.0 - level) / 2.0);
             return sm::spearmanHalfwidth(n, rho, z);
         }},
    };
    return table;
}

const Method* findMethod(const std::string& id) {
    for (const auto& [name, m] : methods())
        if (name == id) return &m;
    return nullptr;
}

// ---- comparison under the declared tolerance classes (exact, rel:<x>, published:<d>)

bool withinTolerance(double expected, double got, const std::string& tol, bool& known) {
    known = true;
    if (tol == "exact") return expected == got;
    if (tol.rfind("rel:", 0) == 0) {
        const double rel = std::stod(tol.substr(4));
        return std::fabs(expected - got) <= rel * std::max(std::fabs(expected), std::fabs(got));
    }
    if (tol.rfind("published:", 0) == 0) {
        const int digits = std::stoi(tol.substr(10));
        return std::fabs(expected - got) <= 0.5 * std::pow(10.0, -digits);
    }
    known = false;
    return false;
}

std::string shown(const JValue& v) {
    if (v.isNull()) return "null";
    if (v.kind == JValue::Kind::Array) {
        std::string o = "[";
        for (std::size_t i = 0; i < v.arr.size(); ++i) o += (i ? ", " : "") + shown(v.arr[i]);
        return o + "]";
    }
    if (v.kind == JValue::Kind::String) return sm::quote(v.str);
    if (v.kind == JValue::Kind::Number) return sm::formatNumber(v.num);
    return "?";
}

// Returns an empty string when the field agrees, else the mismatch text.
std::string compareField(const std::string& field, const JValue& expected, const Result& got, const JValue* tolObj) {
    const JValue* tolV = tolObj ? member(*tolObj, field) : nullptr;
    if (tolV == nullptr || tolV->kind != JValue::Kind::String) return "MISMATCH " + field + " has no declared tolerance";
    const std::string tol = tolV->str;
    const auto it = got.find(field);
    const sm::Field g = it == got.end() ? sm::null() : it->second;
    const std::string gotText = it == got.end() ? "missing" : sm::fieldJson(g);
    const std::string head = "MISMATCH " + field + " expected " + shown(expected) + " got " + gotText + " (" + tol + ")";
    if (expected.isNull()) return g.kind == sm::Field::Kind::Null ? "" : head;
    if (expected.kind == JValue::Kind::Array) {
        if (g.kind != sm::Field::Kind::List || g.list.size() != expected.arr.size()) return head;
        for (std::size_t i = 0; i < g.list.size(); ++i) {
            if (expected.arr[i].kind != JValue::Kind::Number) return head;
            bool known = true;
            const bool ok = withinTolerance(expected.arr[i].num, g.list[i], tol, known);
            if (!known) return "MISMATCH " + field + " unknown tolerance class " + tol;
            if (!ok) return head;
        }
        return "";
    }
    if (expected.kind == JValue::Kind::String)
        return (g.kind == sm::Field::Kind::Text && g.text == expected.str) ? "" : head;
    if (expected.kind != JValue::Kind::Number) return head;
    double value = 0.0;
    if (g.kind == sm::Field::Kind::Number) value = g.num;
    else if (g.kind == sm::Field::Kind::Integer) value = static_cast<double>(g.integer);
    else return head;
    bool known = true;
    const bool ok = withinTolerance(expected.num, value, tol, known);
    if (!known) return "MISMATCH " + field + " unknown tolerance class " + tol;
    return ok ? "" : head;
}

const std::vector<std::string> kPValueFields = {"p_greater", "p_less", "p_two_sided"};

// ---- runs

int runCases(const std::string& methodId, const Method& method, const JValue& doc, const Options& opt, bool check) {
    const JValue* cases = member(doc, "cases");
    if (cases == nullptr || cases->kind != JValue::Kind::Array) {
        std::cerr << "oracle stats methods: io: no \"cases\" array\n";
        return 3;
    }
    std::vector<std::pair<std::string, Result>> results;
    for (const JValue& c : cases->arr) {
        const JValue* nameV = member(c, "name");
        const std::string name = (nameV && nameV->kind == JValue::Kind::String) ? nameV->str : "?";
        const JValue* args = member(c, "args");
        try {
            if (args == nullptr || args->kind != JValue::Kind::Object) throw Refusal("args", "missing");
            results.emplace_back(name, method(*args, opt));
        } catch (const Refusal& r) {
            std::cerr << "oracle stats methods: " << name << ": " << r.field << ": " << r.reason << "\n";
            return 5;
        }
    }
    if (!check) {
        std::cout << "{\"method\": " << sm::quote(methodId) << ", \"results\": [";
        for (std::size_t i = 0; i < results.size(); ++i)
            std::cout << (i ? ", " : "") << sm::resultJson(results[i].first, results[i].second);
        std::cout << "]}\n";
        return 0;
    }
    int passed = 0, total = 0, crossChecks = 0;
    bool allOk = true;
    for (std::size_t i = 0; i < cases->arr.size(); ++i) {
        const JValue& c = cases->arr[i];
        const std::string& name = results[i].first;
        const Result& got = results[i].second;
        ++total;
        const JValue* expect = member(c, "expect");
        if (expect == nullptr || expect->kind != JValue::Kind::Object || expect->obj.empty()) {
            std::cout << "case " << name << ": MISMATCH no expectations\n";
            allOk = false;
            continue;
        }
        const JValue* tol = member(c, "tol");
        std::vector<std::string> problems;
        for (const auto& [field, ev] : expect->obj) {
            const std::string p = compareField(field, ev, got, tol);
            if (!p.empty()) problems.push_back(p);
        }
        // Cross-check (research protocol review S2): every case with m <= 25 is recomputed by the polynomial method
        // and its p values must agree with enumeration within relative 1e-12.
        const JValue* cross = member(c, "cross_check");
        if (cross && cross->kind == JValue::Kind::String && cross->str == "polynomial") {
            JValue forced = *member(c, "args");
            bool replaced = false;
            for (auto& [k, v] : forced.obj)
                if (k == "algorithm") { v.kind = JValue::Kind::String; v.str = "polynomial"; replaced = true; }
            if (!replaced) {
                JValue s;
                s.kind = JValue::Kind::String;
                s.str = "polynomial";
                forced.obj.emplace_back("algorithm", s);
            }
            const Result poly = method(forced, opt);
            ++crossChecks;
            for (const std::string& f : kPValueFields) {
                bool known = true;
                const double a = got.at(f).num, b = poly.at(f).num;
                if (!withinTolerance(a, b, "rel:1e-12", known))
                    problems.push_back("CROSS-CHECK " + f + " enumeration " + sm::formatNumber(a) + " polynomial " +
                                       sm::formatNumber(b));
            }
        }
        if (problems.empty()) {
            std::cout << "case " << name << ": ok\n";
            ++passed;
        } else {
            for (const std::string& p : problems) std::cout << "case " << name << ": " << p << "\n";
            allOk = false;
        }
    }
    std::cout << "oracle stats methods check: " << passed << "/" << total << " cases, " << crossChecks
              << " polynomial cross-checks\n";
    return allOk ? 0 : 1;
}

// ---- MG-1048 Monte Carlo check against an MG-721 exact bootstrap distribution (oracle.stats_bootstrap_mc)
//
// For each case with `exact_distribution` ([[value, probability], ...]): the exact quantile at q is the smallest value
// whose cumulative probability reaches q; the Monte Carlo bound must lie within max(0.02 x exact width, 3 x SE),
// SE = sqrt(q (1 - q) / B) / f, f = the value's probability / its gap ((next - previous) / 2, one-sided at an end)
// (research R3, frozen before any run).
int runMcReference(const Method& method, const JValue& doc, const Options& opt) {
    const JValue* cases = member(doc, "cases");
    if (cases == nullptr || cases->kind != JValue::Kind::Array) {
        std::cerr << "oracle stats methods: io: no \"cases\" array\n";
        return 3;
    }
    int bounds = 0, within = 0, used = 0;
    for (const JValue& c : cases->arr) {
        const JValue* dist = member(c, "exact_distribution");
        if (dist == nullptr || dist->kind != JValue::Kind::Array || dist->arr.empty()) continue;
        ++used;
        const JValue* nameV = member(c, "name");
        const std::string name = (nameV && nameV->kind == JValue::Kind::String) ? nameV->str : "?";
        const JValue& args = *member(c, "args");
        std::vector<std::pair<double, double>> d;
        for (const JValue& e : dist->arr) d.emplace_back(e.arr.at(0).num, e.arr.at(1).num);
        std::sort(d.begin(), d.end());
        const double level = numberArg(args, "level", 0.95, false);
        const Result got = method(args, opt);
        auto exactAt = [&](double q) {
            double cum = 0.0;
            for (std::size_t i = 0; i < d.size(); ++i) {
                cum += d[i].second;
                if (cum >= q) return i;
            }
            return d.size() - 1;
        };
        const double alpha = 1.0 - level;
        const double qs[2] = {alpha / 2.0, 1.0 - alpha / 2.0};
        const std::size_t at[2] = {exactAt(qs[0]), exactAt(qs[1])};
        const double width = d[at[1]].first - d[at[0]].first;
        const char* names[2] = {"low", "high"};
        for (int b = 0; b < 2; ++b) {
            const std::size_t i = at[b];
            const double prev = i > 0 ? d[i - 1].first : d[i].first;
            const double next = i + 1 < d.size() ? d[i + 1].first : d[i].first;
            double gap = (next - prev) / ((i > 0 && i + 1 < d.size()) ? 2.0 : 1.0);
            const double f = gap > 0.0 ? d[i].second / gap : 0.0;
            const double se = f > 0.0 ? std::sqrt(qs[b] * (1.0 - qs[b]) / static_cast<double>(opt.mc.resamples)) / f : 0.0;
            const double tol = std::max(0.02 * width, 3.0 * se);
            const double mc = got.at(names[b]).num;
            const double diff = std::fabs(mc - d[i].first);
            const bool ok = diff <= tol;
            ++bounds;
            if (ok) ++within;
            std::cout << "case " << name << " " << names[b] << ": mc " << sm::formatNumber(mc) << " exact "
                      << sm::formatNumber(d[i].first) << " diff " << sm::formatNumber(diff) << " tolerance "
                      << sm::formatNumber(tol) << " (0.02 x width " << sm::formatNumber(0.02 * width) << ", 3 x SE "
                      << sm::formatNumber(3.0 * se) << "): " << (ok ? "ok" : "OUTSIDE") << "\n";
        }
    }
    std::cout << "oracle stats bootstrap mc: " << within << "/" << bounds << " bounds within tolerance over " << used
              << " cases (seed " << opt.mc.seed << ", stream " << opt.mc.stream << ", " << opt.mc.resamples
              << " resamples)\n";
    return (used > 0 && within == bounds) ? 0 : 1;
}

// ---- MG-1048 three-way parity rows (governance.r6_stats_parity_native)
//
// ROWS.json: {"rows": [{"group", "method", "name", "args", "fields": {oracle_field: {"path", "tol"}}, "product",
// "python" (null when the Python leg is Not Run), "planted" (optional), "known" (optional {field: divergence id})}]}.
// A `known` field (parity/divergences.json, classified under FR-018, awaiting research's ruling) that disagrees is
// reported KNOWN and not counted; one that agrees again is a stale entry and fails the run. A path is slash-separated keys and array
// positions; `*` maps over an array; a `count:` prefix counts the true entries. Every field is compared product with
// native, Python with native and product with Python. A planted row must be flagged by product-vs-native and, when the
// Python leg ran, by product-vs-Python.

struct PValue {
    bool missing = false;
    bool null = false;
    std::vector<double> v;
};

void collect(const JValue& node, const std::vector<std::string>& seg, std::size_t i, PValue& out) {
    if (out.missing) return;
    if (i == seg.size()) {
        if (node.isNull()) out.null = true;
        else if (node.kind == JValue::Kind::Number) out.v.push_back(node.num);
        else if (node.kind == JValue::Kind::Bool) out.v.push_back(node.b ? 1.0 : 0.0);
        else if (node.kind == JValue::Kind::Array)
            for (const JValue& e : node.arr) collect(e, seg, i, out);
        else out.missing = true;
        return;
    }
    if (seg[i] == "*") {
        if (node.kind != JValue::Kind::Array) { out.missing = true; return; }
        for (const JValue& e : node.arr) collect(e, seg, i + 1, out);
        return;
    }
    if (node.kind == JValue::Kind::Array) {
        const std::size_t k = static_cast<std::size_t>(std::stoul(seg[i]));
        if (k >= node.arr.size()) { out.missing = true; return; }
        collect(node.arr[k], seg, i + 1, out);
        return;
    }
    const JValue* next = member(node, seg[i]);
    if (next == nullptr) { out.missing = true; return; }
    collect(*next, seg, i + 1, out);
}

PValue extract(const JValue& root, std::string path) {
    bool count = false;
    if (path.rfind("count:", 0) == 0) {
        count = true;
        path = path.substr(6);
    }
    std::vector<std::string> seg;
    for (std::size_t at; (at = path.find('/')) != std::string::npos; path = path.substr(at + 1)) seg.push_back(path.substr(0, at));
    if (!path.empty()) seg.push_back(path);
    PValue out;
    collect(root, seg, 0, out);
    if (count && !out.missing) {
        double n = 0.0;
        for (double x : out.v) n += x != 0.0 ? 1.0 : 0.0;
        out.v = {n};
        out.null = false;
    }
    if (out.null && !out.v.empty()) out.missing = true;  // mixed null and numbers: not comparable
    return out;
}

PValue fromField(const Result& r, const std::string& field) {
    PValue out;
    const auto it = r.find(field);
    if (it == r.end()) { out.missing = true; return out; }
    const sm::Field& f = it->second;
    if (f.kind == sm::Field::Kind::Null) out.null = true;
    else if (f.kind == sm::Field::Kind::Number) out.v = {f.num};
    else if (f.kind == sm::Field::Kind::Integer) out.v = {static_cast<double>(f.integer)};
    else if (f.kind == sm::Field::Kind::List) out.v = f.list;
    else out.missing = true;
    return out;
}

std::string pshown(const PValue& p) {
    if (p.missing) return "missing";
    if (p.null) return "null";
    if (p.v.size() == 1) return sm::formatNumber(p.v[0]);
    std::string o = "[";
    for (std::size_t i = 0; i < p.v.size(); ++i) o += (i ? ", " : "") + sm::formatNumber(p.v[i]);
    return o + "]";
}

bool agree(const PValue& a, const PValue& b, const std::string& tol) {
    if (a.missing || b.missing) return false;
    if (a.null || b.null) return a.null && b.null;
    if (a.v.size() != b.v.size()) return false;
    for (std::size_t i = 0; i < a.v.size(); ++i) {
        bool known = true;
        if (!withinTolerance(a.v[i], b.v[i], tol, known) || !known) return false;
    }
    return true;
}

int runParity(const JValue& doc) {
    const JValue* rows = member(doc, "rows");
    if (rows == nullptr || rows->kind != JValue::Kind::Array) {
        std::cerr << "oracle stats methods: io: no \"rows\" array\n";
        return 3;
    }
    struct GroupCount { int rows = 0, values = 0, disagree = 0, pythonRows = 0, planted = 0, caught = 0, known = 0; };
    std::map<std::string, GroupCount> groups;
    int disagreements = 0, missed = 0, stale = 0;
    for (const JValue& row : rows->arr) {
        const std::string group = member(row, "group")->str, methodId = member(row, "method")->str,
                          name = member(row, "name")->str;
        const JValue* plantedV = member(row, "planted");
        const bool planted = plantedV != nullptr && plantedV->kind == JValue::Kind::Bool && plantedV->b;
        const JValue* product = member(row, "product");
        const JValue* python = member(row, "python");
        const JValue* known = member(row, "known");
        const bool havePython = python != nullptr && !python->isNull();
        GroupCount& g = groups[group];
        const std::string tag = group + "/" + name + (planted ? " (planted)" : "");
        const Method* m = findMethod(methodId);
        Result native;
        bool refused = false;
        try {
            if (m == nullptr) throw Refusal("method", "unknown " + methodId);
            Options opt;
            native = (*m)(*member(row, "args"), opt);
        } catch (const Refusal& r) {
            refused = true;
            std::cout << "row " << tag << ": native refused " << r.field << ": " << r.reason << "\n";
        }
        if (planted) ++g.planted;
        else {
            ++g.rows;
            if (havePython) ++g.pythonRows;
        }
        bool productFlagged = refused, pythonFlagged = !havePython || refused;
        if (refused && !planted) { ++g.disagree; ++disagreements; }
        if (!refused)
            for (const auto& [field, spec] : member(row, "fields")->obj) {
                const std::string path = member(spec, "path")->str, tol = member(spec, "tol")->str;
                const PValue nv = fromField(native, field);
                const PValue pv = product ? extract(*product, path) : PValue{true, false, {}};
                const bool pn = agree(pv, nv, tol);
                bool yn = true, py = true;
                PValue yv;
                if (havePython) {
                    yv = extract(*python, path);
                    yn = agree(yv, nv, tol);
                    py = agree(pv, yv, tol);
                }
                if (!pn) productFlagged = true;
                if (!py) pythonFlagged = true;
                const bool ok = pn && yn && py;
                const JValue* knownId = (known && !planted) ? member(*known, field) : nullptr;
                std::string verdict = ok ? "agree" : "DISAGREE";
                if (!planted) {
                    ++g.values;
                    if (knownId && !ok) {
                        verdict = "KNOWN " + knownId->str + " (pending ruling, PROTOCOL.md Divergence)";
                        ++g.known;
                    } else if (knownId && ok) {
                        verdict = "STALE known divergence " + knownId->str + " (agrees now; remove the entry)";
                        ++stale;
                    } else if (!ok) {
                        ++g.disagree;
                        ++disagreements;
                    }
                }
                std::cout << "row " << tag << " " << field << ": product " << pshown(pv) << " python "
                          << (havePython ? pshown(yv) : std::string("not run")) << " native " << pshown(nv) << " ("
                          << tol << "): " << verdict << "\n";
            }
        if (planted) {
            const bool caught = productFlagged && pythonFlagged;
            if (caught) ++g.caught;
            else ++missed;
            std::cout << "planted " << group << "/" << name << ": " << (caught ? "caught" : "MISSED") << "\n";
        }
    }
    int total = 0, values = 0;
    for (const auto& [name, g] : groups) {
        std::cout << "parity group " << name << ": " << g.rows << " rows, " << g.values << " values, " << g.disagree
                  << " disagreements, python leg " << (g.pythonRows == g.rows ? "run" : g.pythonRows == 0 ? "Not Run" : "partial")
                  << ", planted " << g.caught << "/" << g.planted << " caught, " << g.known << " known divergences\n";
        total += g.rows;
        values += g.values;
    }
    int known = 0;
    for (const auto& [name, g] : groups) known += g.known;
    std::cout << "oracle stats parity: " << total << " rows, " << values << " values, " << disagreements
              << " disagreements, " << known << " known divergences, " << stale << " stale, " << missed
              << " planted missed\n";
    return (disagreements == 0 && missed == 0 && stale == 0) ? 0 : 1;
}

int usage(const std::string& why) {
    std::cerr << "oracle stats methods: usage: " << why
              << "\n  mg_oracle_stats_methods <method> (--in|--check) FILE [--plant ties-ordinal|holm-step|index-off-by-one]"
                 " [--indices FILE | --mc-seed S --mc-stream T --mc-resamples B] [--export-indices FILE]"
                 "\n  mg_oracle_stats_methods <method> --mc-reference FILE --mc-seed S --mc-stream T --mc-resamples B"
                 "\n  mg_oracle_stats_methods --parity ROWS.json | --pcg32 SEED STREAM COUNT | --list\n";
    return 2;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        std::vector<std::string> args(argv + 1, argv + argc);
        if (args.size() == 1 && args[0] == "--list") {
            for (const auto& [name, m] : methods()) std::cout << name << "\n";
            return 0;
        }
        if (args.size() == 2 && args[0] == "--parity") {
            JValue doc;
            try {
                doc = oracle::readJsonFile(args[1]);
            } catch (const std::exception& e) {
                std::cerr << "oracle stats methods: io: " << e.what() << "\n";
                return 3;
            }
            return runParity(doc);
        }
        if (args.size() == 4 && args[0] == "--pcg32") {
            sm::Pcg32 rng(std::stoull(args[1]), std::stoull(args[2]));
            const unsigned long count = std::stoul(args[3]);
            for (unsigned long i = 0; i < count; ++i)
                std::cout << (i ? " " : "") << "0x" << std::hex << std::setw(8) << std::setfill('0') << rng.next();
            std::cout << std::dec << "\n";
            return 0;
        }
        if (args.empty()) return usage("no method");
        const std::string methodId = args[0];
        const Method* method = findMethod(methodId);
        if (method == nullptr) return usage("unknown method " + methodId);
        std::string file;
        bool check = false, haveMode = false, mcReference = false;
        int mcParts = 0;
        Options opt;
        const bool boot = methodId == "percentile_bootstrap_ci" || methodId == "cluster_bootstrap_ci" || methodId == "bca_ci";
        for (std::size_t i = 1; i < args.size(); ++i) {
            if ((args[i] == "--in" || args[i] == "--check") && i + 1 < args.size() && !haveMode) {
                check = args[i] == "--check";
                haveMode = true;
                file = args[++i];
            } else if (args[i] == "--plant" && i + 1 < args.size() && args[i + 1] == "ties-ordinal") {
                if (methodId != "wilcoxon_signed_rank_exact" && methodId != "sign_test" && methodId != "hodges_lehmann")
                    return usage("--plant ties-ordinal applies to Wilcoxon, sign test and Hodges-Lehmann only");
                opt.tiesOrdinal = true;
                ++i;
            } else if (args[i] == "--plant" && i + 1 < args.size() && args[i + 1] == "holm-step") {
                if (methodId != "holm") return usage("--plant holm-step applies to holm only");
                opt.holmStep = true;
                ++i;
            } else if (args[i] == "--plant" && i + 1 < args.size() && args[i + 1] == "index-off-by-one") {
                if (!boot) return usage("--plant index-off-by-one applies to the bootstrap methods only");
                opt.indexOffByOne = true;
                ++i;
            } else if (args[i] == "--mc-reference" && i + 1 < args.size() && !haveMode && boot) {
                mcReference = true;
                haveMode = true;
                file = args[++i];
            } else if (boot && args[i] == "--indices" && i + 1 < args.size()) {
                opt.indicesCli = args[++i];
            } else if (boot && args[i] == "--export-indices" && i + 1 < args.size()) {
                opt.exportIndices = args[++i];
            } else if (boot && (args[i] == "--mc-seed" || args[i] == "--mc-stream" || args[i] == "--mc-resamples") &&
                       i + 1 < args.size()) {
                const std::string& v = args[i + 1];
                if (v.empty() || v.find_first_not_of("0123456789") != std::string::npos || v.size() > 19)
                    return usage(args[i] + " needs a non-negative integer");
                const std::uint64_t x = std::stoull(v);
                if (args[i] == "--mc-seed") opt.mc.seed = x;
                else if (args[i] == "--mc-stream") opt.mc.stream = x;
                else opt.mc.resamples = static_cast<std::size_t>(x);
                ++mcParts;
                ++i;
            } else {
                return usage("unknown option " + args[i]);
            }
        }
        if (!haveMode) return usage("--in or --check is required");
        if (mcParts != 0 && mcParts != 3) return usage("--mc-seed, --mc-stream and --mc-resamples go together");
        opt.mcCli = mcParts == 3;
        if (opt.mcCli && !opt.indicesCli.empty()) return usage("--indices and --mc-* exclude each other");
        if (mcReference && !opt.mcCli) return usage("--mc-reference needs --mc-seed, --mc-stream and --mc-resamples");
        opt.caseDir = std::filesystem::path(file).parent_path().string();
        JValue doc;
        try {
            doc = oracle::readJsonFile(file);
        } catch (const std::exception& e) {
            std::cerr << "oracle stats methods: io: " << e.what() << "\n";
            return 3;
        }
        if (mcReference) {
            try {
                return runMcReference(*method, doc, opt);
            } catch (const Refusal& r) {
                std::cerr << "oracle stats methods: " << r.field << ": " << r.reason << "\n";
                return 5;
            }
        }
        return runCases(methodId, *method, doc, opt, check);
    } catch (const std::exception& e) {
        std::cerr << "oracle stats methods: internal error: " << e.what() << "\n";
        return 1;
    }
}
