// MG-905 (Round 7 G7b): stats.py validation (MG-721) with the C++ functions: the REFERENCE_CALLS, check_reference, the
// cluster-bootstrap coverage simulation and the validated-methods document, re-bound to the C++ functions (each id with
// a deviation entry). Research decisions: specs/905-mg-905-studio-stats-validate-and-rebind/research.md D1-D7.
// Qt-free, network-free, part of mg_core.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <typeinfo>
#include <vector>

#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/core/python_math.h"

namespace mg::xstats {

namespace {

constexpr std::uint64_t kSimSeed = 20261203;
constexpr int kSimReps = 1000;
constexpr int kSimResamples = 999;
constexpr int kSimClusterSize = 10;
constexpr int kSimWorkers = 4;
constexpr const char* kDeviationDate = "2026-12-07";
constexpr const char* kDeviationReason =
    "MG-905 re-binding (Round 7 Q1 option A): the C++ port reproduces the reference file exactly (core.r7_stats_validate) "
    "and equals stats.py on every parity case (governance.r6_stats_parity); stats.py stays the parity oracle";

std::vector<double> numbers(const Json& a) {
    std::vector<double> v;
    if (a.isArray())
        for (const auto& x : a.asArray()) v.push_back(isPyNumber(x) ? pyNumber(x) : std::nan(""));
    return v;
}

std::vector<std::vector<double>> groupsOf(const Json& a) {
    std::vector<std::vector<double>> g;
    if (a.isArray())
        for (const auto& c : a.asArray()) g.push_back(numbers(c));
    return g;
}

// args[key] as Python `a[key]` would read it: a missing key raises KeyError.
const Json& arg(const Json& a, const char* key) {
    if (!a.isObject() || !a.contains(key)) throw std::out_of_range(std::string("'") + key + "'");
    return a.asObject().at(key);
}

Json fields(const Json& r, std::initializer_list<const char*> names) {
    Json o = Json::object();
    for (const char* n : names) o[n] = r.contains(n) ? r.asObject().at(n) : Json();
    return o;
}

Json one(const char* key, const Json& v) {
    Json o = Json::object();
    o[key] = v;
    return o;
}

double pyNumberOr(const Json& a, const char* key, double fallback) {
    return a.isObject() && a.contains(key) ? pyNumber(a.asObject().at(key)) : fallback;
}

// stats.py `_undefined(v)`: None or a float NaN.
bool undefinedValue(const Json& v) { return v.isNull() || (v.isNumber() && !v.isInt() && std::isnan(v.asDouble())); }

// stats.py `_close(got, want, tol)`.
bool closeTo(const Json& got, const Json& want, double tol) {
    if (want.isArray()) {
        if (!got.isArray() || got.size() != want.size()) return false;
        for (std::size_t i = 0; i < want.size(); ++i)
            if (!closeTo(got.asArray()[i], want.asArray()[i], tol)) return false;
        return true;
    }
    if (want.isNull()) return undefinedValue(got);
    return isPyNumber(got) && !undefinedValue(got) && std::fabs(pyNumber(got) - pyNumber(want)) <= tol;
}

// repr(got.get(key)): stats.py returns interval90 of tost_paired as a tuple.
std::string reprGot(const std::string& id, const std::string& key, const Json& v) {
    if (id == "tost" && key == "interval90" && v.isArray()) {
        std::string out = "(";
        for (std::size_t i = 0; i < v.size(); ++i) out += (i ? ", " : "") + pyReprJson(v.asArray()[i]);
        return out + (v.size() == 1 ? ",)" : ")");
    }
    return pyReprJson(v);
}

// The Python exception type stats.py would raise for a C++ exception (spec Clarifications Q1).
std::string pyExceptionText(const std::exception& e) {
    const std::string what = e.what();
    if (dynamic_cast<const std::overflow_error*>(&e)) return "OverflowError: " + what;
    if (dynamic_cast<const std::out_of_range*>(&e)) return "KeyError: " + what;
    if (what.find("division by zero") != std::string::npos) return "ZeroDivisionError: " + what;
    if (dynamic_cast<const std::bad_cast*>(&e) || what.find("not a") != std::string::npos) return "TypeError: " + what;
    return "ValueError: " + what;
}

bool readText(const std::string& path, std::string& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}

// `coverage(hits)`: (share of "1", its Monte Carlo SE).
std::pair<double, double> coverage(const std::string& hits) {
    std::size_t ones = 0;
    for (char ch : hits) ones += ch == '1';
    const double n = static_cast<double>(hits.size());
    const double c = static_cast<double>(ones) / n;
    return {c, pymath::sqrt(c * (1 - c) / n)};
}

double simTruth(const std::string& statistic) { return statistic == "proportion" ? 0.3 : 0.5; }

// `min_validated_clusters(cells)`: the smallest k such that every cell at k or above reaches the target; null if none.
Json minValidatedClusters(const Json& cells) {
    std::vector<std::int64_t> ks;
    for (const auto& c : cells.asArray())
        if (std::find(ks.begin(), ks.end(), c["k"].asInt()) == ks.end()) ks.push_back(c["k"].asInt());
    std::sort(ks.rbegin(), ks.rend());
    Json best;
    for (const auto k : ks) {
        bool all = true;
        for (const auto& c : cells.asArray())
            if (c["k"].asInt() >= k && !(c["coverage"].asDouble() >= kCoverageTarget)) all = false;
        if (!all) break;
        best = Json(k);
    }
    return best;
}

}  // namespace

const std::vector<MethodBinding>& methodBindings() {
    static const std::vector<MethodBinding> b = {
        {"exact_mcnemar", "mcnemar_exact", "mcnemarExact", "proportion"},
        {"exact_binomial", "binomial_exact", "binomialExact", "proportion"},
        {"sign_test", "sign_test", "signTest", "paired"},
        {"wilcoxon_signed_rank_exact", "wilcoxon_signed_rank", "wilcoxonSignedRank", "paired"},
        {"hodges_lehmann", "hodges_lehmann", "hodgesLehmann", "paired"},
        {"percentile_bootstrap_ci", "percentile_bootstrap_ci", "percentileBootstrapCi", "bootstrap"},
        {"cluster_bootstrap_ci", "cluster_bootstrap_ci", "clusterBootstrapCi", "bootstrap"},
        {"cluster_mean_t", "cluster_mean_t", "clusterMeanT", "association"},
        {"holm", "holm", "holm", "adjust"},
        {"bh_fdr", "bh", "bh", "adjust"},
        {"wilson_ci", "wilson", "wilson", "proportion"},
        {"rule_of_three", "rule_of_three", "ruleOfThree", "proportion"},
        {"spearman", "spearman", "spearman", "association"},
        {"kendall_tau_b", "kendall_tau_b", "kendallTauB", "association"},
        {"tost", "tost_paired", "tostPaired", "paired"},
        {"mann_whitney_auc", "auc_mann_whitney", "aucMannWhitney", "association"},
        {"permutation_test", "permutation_test", "permutationTest", "paired"},
        {"fisher_exact", "fisher_exact", "fisherExact", "proportion"},
        {"icc_oneway", "icc1", "icc1", "association"},
        {"cohen_kappa", "cohen_kappa", "cohenKappa", "association"}};
    return b;
}

Json referenceCall(const std::string& id, const Json& a) {
    if (id == "exact_mcnemar")
        return one("p", mcnemarExact(arg(a, "b").asInt(), arg(a, "c").asInt(), a.contains("alternative") ? a["alternative"].asString() : "two-sided"));
    if (id == "exact_binomial")
        return fields(binomialExact(arg(a, "k").asInt(), arg(a, "n").asInt(), pyNumber(arg(a, "p0"))), {"p_two_sided", "p_greater", "p_less"});
    if (id == "sign_test") return fields(signTest(numbers(arg(a, "diffs"))), {"n", "p_two_sided", "p_greater", "p_less"});
    if (id == "wilcoxon_signed_rank_exact")
        return fields(wilcoxonSignedRank(numbers(arg(a, "diffs"))), {"w_plus", "p_two_sided", "p_greater", "p_less"});
    if (id == "hodges_lehmann") return one("estimate", hodgesLehmann(numbers(arg(a, "diffs")), 1)["estimate"]);
    if (id == "percentile_bootstrap_ci" || id == "cluster_bootstrap_ci") {
        const Statistic m = [](const std::vector<double>& v) { return mean(v); };
        const Json row = id == "percentile_bootstrap_ci"
                             ? percentileBootstrapCi(numbers(arg(a, "units")), m, kBootstrapResamples, kBootstrapSeed, 0.95, "statistic")
                             : clusterBootstrapCi(groupsOf(arg(a, "clusters")), m, kBootstrapResamples, kBootstrapSeed, 0.95, "statistic");
        Json o = Json::object();
        o["estimate"] = row["estimate"];
        o["low"] = row["interval"].asArray()[0];
        o["high"] = row["interval"].asArray()[1];
        return o;
    }
    if (id == "cluster_mean_t")
        return fields(clusterMeanT(groupsOf(arg(a, "clusters")), pyNumberOr(a, "mu", 0.0)), {"t", "df", "p_two_sided", "p_greater", "p_less"});
    if (id == "holm" || id == "bh_fdr") {
        std::vector<PCell> cells;
        const auto& ps = arg(a, "p").asArray();
        for (std::size_t i = 0; i < ps.size(); ++i)
            cells.emplace_back(Json(static_cast<std::int64_t>(i)), ps[i].isNull() ? std::nullopt : std::optional<double>(pyNumber(ps[i])));
        const bool isHolm = id == "holm";
        const Json rows = isHolm ? holm(cells, pyNumberOr(a, "alpha", 0.05)) : bh(cells, pyNumberOr(a, "q", 0.05));
        Json o = Json::object(), adj = Json::array();
        std::int64_t rejected = 0;
        for (const auto& r : rows.asArray()) {
            adj.push(r["adjusted_p"]);
            rejected += r["rejected"].asBool() ? 1 : 0;
        }
        o["adjusted_p"] = adj;
        o["rejected"] = rejected;
        return o;
    }
    if (id == "wilson_ci") {
        const auto w = wilson(arg(a, "k").asInt(), arg(a, "n").asInt());
        Json o = Json::object();
        o["low"] = w.first;
        o["high"] = w.second;
        return o;
    }
    if (id == "rule_of_three") return one("upper", ruleOfThree(arg(a, "events").asInt(), arg(a, "n").asInt())["upper"]);
    if (id == "spearman") return one("rho", spearman(numbers(arg(a, "x")), numbers(arg(a, "y"))));
    if (id == "kendall_tau_b") return one("tau_b", kendallTauB(numbers(arg(a, "x")), numbers(arg(a, "y"))));
    if (id == "tost")
        return fields(tostPaired(numbers(arg(a, "diffs")), pyNumber(arg(a, "margin")), arg(a, "margin").isInt()),
                      {"p_lower", "p_upper", "p_tost", "interval90"});
    if (id == "mann_whitney_auc") return one("auc", aucMannWhitney(numbers(arg(a, "high")), numbers(arg(a, "low"))));
    if (id == "permutation_test") return one("p_two_sided", permutationTest(numbers(arg(a, "diffs")))["p_two_sided"]);
    if (id == "fisher_exact") {
        const auto& t = arg(a, "table").asArray();
        if (t.size() != 4) throw std::invalid_argument("fisher_exact() takes 4 positional arguments");
        return fields(fisherExact(t[0].asInt(), t[1].asInt(), t[2].asInt(), t[3].asInt()), {"p_two_sided", "p_greater", "p_less"});
    }
    if (id == "icc_oneway") return one("icc", icc1(groupsOf(arg(a, "groups")), 1)["estimate"]);
    if (id == "cohen_kappa") {
        const auto& r1 = arg(a, "rater1").asArray();
        const auto& r2 = arg(a, "rater2").asArray();
        return one("kappa", cohenKappa(std::vector<Json>(r1.begin(), r1.end()), std::vector<Json>(r2.begin(), r2.end()))["kappa"]);
    }
    return Json();
}

std::vector<std::string> checkReference(const Json& doc) {
    const std::string mid = arg(doc, "id").isString() ? doc["id"].asString() : pyReprJson(doc["id"]);
    std::string fn;
    for (const auto& b : methodBindings())
        if (b.id == mid) fn = b.oracle;
    const Json given = doc.contains("function") ? doc["function"] : Json();
    if (fn.empty() || !given.isString() || given.asString() != fn) return {mid + ": not a validated id or wrong function " + pyReprJson(given)};
    std::vector<std::string> failures;
    for (const auto& c : arg(doc, "cases").asArray()) {
        const std::string name = pyStr(arg(c, "name"));
        Json got;
        try {
            got = referenceCall(mid, arg(c, "args"));
        } catch (const std::exception& e) {
            failures.push_back(name + ": " + pyExceptionText(e));
            continue;
        }
        const double tol = c.contains("tolerance") ? pyNumber(c["tolerance"]) : kToleranceClosed;
        if (c.contains("expect"))
            for (const auto& [key, want] : c["expect"].asObject()) {
                const Json g = got.contains(key) ? got.asObject().at(key) : Json();
                if (!closeTo(g, want, tol))
                    failures.push_back(name + ": " + key + " = " + reprGot(mid, key, g) + ", expected " + pyReprJson(want) + " (tolerance " +
                                       pyFormatG(tol) + ")");
            }
        if (c.contains("exact_distribution")) {
            const auto& dist = c["exact_distribution"].asArray();
            for (const auto& [key, tail] : {std::pair<const char*, double>{"low", 0.025}, {"high", 0.975}}) {
                const Json g = got.contains(key) ? got.asObject().at(key) : Json();
                if (g.isNull()) throw std::out_of_range(std::string("'") + key + "'");
                const double limit = pyNumber(g);
                std::vector<double> below, atOrBelow;
                for (const auto& vp : dist) {
                    const double v = pyNumber(vp.asArray()[0]), p = pyNumber(vp.asArray()[1]);
                    if (v < limit - 1e-12) below.push_back(p);
                    if (v <= limit + 1e-12) atOrBelow.push_back(p);
                }
                const double lo = pySum(below), at = pySum(atOrBelow);
                if (!(lo - kToleranceResampled <= tail && tail <= at + kToleranceResampled))
                    failures.push_back(name + ": " + key + " = " + pyReprJson(g) + " has exact mass [" + pyFormatFixed(lo, 4) + ", " +
                                       pyFormatFixed(at, 4) + "] below it, nominal " + pyRepr(tail));
            }
        }
    }
    return failures;
}

std::vector<SimCell> simCells() {
    std::vector<SimCell> out;
    int i = 0;
    for (const char* s : {"proportion", "shift"})
        for (const double icc : {0.1, 0.3})
            for (const int k : {8, 12, 16, 24}) out.push_back({i++, s, icc, k});
    return out;
}

std::pair<bool, std::optional<bool>> simReplication(const SimCell& cell, int rep, int resamples) {
    const std::uint64_t seed = kSimSeed + 100003ULL * static_cast<std::uint64_t>(cell.cell) + static_cast<std::uint64_t>(rep);
    PyRandom rng(seed);
    const double icc = cell.icc, truth = simTruth(cell.statistic);
    std::vector<std::vector<double>> clusters;
    if (cell.statistic == "proportion") {  // beta-binomial clusters: ICC = 1 / (a + b + 1)
        const double s = 1.0 / icc - 1.0;
        std::vector<double> rates;
        for (int i = 0; i < cell.k; ++i) rates.push_back(rng.betavariate(truth * s, (1 - truth) * s));
        for (const double p : rates) {
            std::vector<double> c;
            for (int j = 0; j < kSimClusterSize; ++j) c.push_back(rng.random() < p ? 1.0 : 0.0);
            clusters.push_back(std::move(c));
        }
    } else {  // normal cluster effect (variance ICC) plus unit error (variance 1 - ICC)
        std::vector<double> effects;
        for (int i = 0; i < cell.k; ++i) effects.push_back(rng.gauss(0.0, pymath::sqrt(icc)));
        for (const double u : effects) {
            std::vector<double> c;
            for (int j = 0; j < kSimClusterSize; ++j) c.push_back(truth + u + rng.gauss(0.0, pymath::sqrt(1 - icc)));
            clusters.push_back(std::move(c));
        }
    }
    const Statistic m = [](const std::vector<double>& v) { return mean(v); };
    const Json row = clusterBootstrapCi(clusters, m, resamples, seed, 0.95, "statistic");
    const Json lo = row["interval"].asArray()[0], hi = row["interval"].asArray()[1];
    const bool hit = !undefinedValue(lo) && pyNumber(lo) <= truth && truth <= pyNumber(hi);
    std::optional<bool> wilsonHit;
    if (cell.statistic == "proportion") {
        std::vector<double> units;
        for (const auto& c : clusters) units.insert(units.end(), c.begin(), c.end());
        const auto w = wilson(static_cast<std::int64_t>(pySum(units)), static_cast<std::int64_t>(units.size()));
        wilsonHit = w.first <= truth && truth <= w.second;
    }
    return {hit, wilsonHit};
}

Json runSimulation(int workers, int reps) {
    const auto cells = simCells();
    struct Job {
        std::size_t cell;
        int first, last;
    };
    std::vector<Job> jobs;
    for (std::size_t c = 0; c < cells.size(); ++c)
        for (int f = 0; f < reps; f += 50) jobs.push_back({c, f, std::min(f + 50, reps)});
    std::vector<std::string> hits(cells.size(), std::string(static_cast<std::size_t>(reps), '?'));
    std::string wilsonHits(static_cast<std::size_t>(reps), '?');
    std::size_t d4 = 0;
    for (std::size_t c = 0; c < cells.size(); ++c)
        if (cells[c].statistic == "proportion" && cells[c].k == 8 && cells[c].icc == 0.3) d4 = c;
    std::atomic<std::size_t> next{0};
    std::vector<std::string> errors(static_cast<std::size_t>(std::max(1, std::min(workers, kSimWorkers))));
    auto work = [&](std::size_t w) {
        try {
            for (std::size_t j; (j = next.fetch_add(1)) < jobs.size();) {
                const Job& job = jobs[j];
                for (int r = job.first; r < job.last; ++r) {  // each thread writes only its own slots
                    const auto [h, wh] = simReplication(cells[job.cell], r, kSimResamples);
                    hits[job.cell][static_cast<std::size_t>(r)] = h ? '1' : '0';
                    if (job.cell == d4) wilsonHits[static_cast<std::size_t>(r)] = wh.value_or(false) ? '1' : '0';
                }
            }
        } catch (const std::exception& e) {
            errors[w] = e.what();
            next.store(jobs.size());
        }
    };
    std::vector<std::thread> pool;
    for (std::size_t w = 0; w < errors.size(); ++w) pool.emplace_back(work, w);
    for (auto& t : pool) t.join();
    for (const auto& e : errors)
        if (!e.empty()) throw std::runtime_error("coverage simulation failed: " + e);

    Json cellRows = Json::array();
    for (std::size_t c = 0; c < cells.size(); ++c) {
        Json row = Json::object();
        row["cell"] = cells[c].cell;
        row["statistic"] = cells[c].statistic;
        row["icc"] = cells[c].icc;
        row["k"] = cells[c].k;
        row["hits"] = hits[c];
        const auto [cov, se] = coverage(hits[c]);
        row["coverage"] = cov;
        row["mc_se"] = se;
        row["truth"] = simTruth(cells[c].statistic);
        cellRows.push(row);
    }
    const auto [wc, wse] = coverage(wilsonHits);
    Json record = Json::object();
    record["schema"] = "mg.stats.cluster_bootstrap_coverage/1";
    record["seed"] = static_cast<std::int64_t>(kSimSeed);
    record["replications"] = kSimReps;
    record["resamples"] = kSimResamples;
    record["cluster_size"] = kSimClusterSize;
    record["threshold"] = kCoverageTarget;
    record["workers"] = kSimWorkers;
    record["seed_rule"] = "seed + 100003 * cell + replication (data and bootstrap)";
    record["cells"] = cellRows;
    record["min_clusters"] = minValidatedClusters(cellRows);
    Json w = Json::object();
    w["statistic"] = "proportion";
    w["k"] = 8;
    w["icc"] = 0.3;
    w["method"] = "wilson_ci (case level)";
    w["hits"] = wilsonHits;
    w["coverage"] = wc;
    w["mc_se"] = wse;
    w["flag"] = wc < kCoverageTarget ? "miscalibrated" : "calibrated";
    record["wilson_d4"] = w;
    return record;
}

Json validatedMethodsDocument(const std::string& referenceDir, const Json& record) {
    Json methods = Json::object(), deviations = Json::array();
    for (const auto& b : methodBindings()) {
        std::vector<std::string> failures;
        std::int64_t cases = 0;
        std::string text;
        const std::string path = referenceDir + "/" + b.id + ".json";
        if (!readText(path, text)) {
            failures = {"reference file unreadable: FileNotFoundError"};
        } else if (auto doc = Json::parse(text); !doc.ok()) {
            failures = {"reference file unreadable: JSONDecodeError"};
        } else {
            try {
                failures = checkReference(doc.value());
                cases = static_cast<std::int64_t>(arg(doc.value(), "cases").size());
            } catch (const std::out_of_range&) {
                failures = {"reference file unreadable: KeyError"};
                cases = 0;
            }
        }
        if (cases == 0 && failures.empty()) failures = {"no reference cases"};
        Json row = Json::object();
        row["status"] = failures.empty() ? "validated" : "failed";
        row["function"] = "mg::xstats::" + b.cppFunction;
        row["command"] = "studio stats " + b.command;
        row["oracle"] = b.oracle;
        row["reference"] = "tests/r6/stats/reference/" + b.id + ".json";
        row["cases"] = cases;
        Json f = Json::array();
        for (const auto& s : failures) f.push(s);
        row["failures"] = f;
        methods[b.id] = row;
        Json d = Json::object();
        d["id"] = b.id;
        d["date"] = kDeviationDate;
        d["reason"] = kDeviationReason;
        d["old"] = "stats.py:" + b.oracle;
        d["new"] = "mg::xstats::" + b.cppFunction;
        deviations.push(d);
    }
    const Json k = record.isObject() && record.contains("min_clusters") ? record["min_clusters"] : Json();
    Json cb = methods["cluster_bootstrap_ci"];
    cb["min_clusters"] = k;
    cb["coverage_record"] = "tests/r6/stats/cluster_bootstrap_coverage.json";
    if (k.isNull()) {
        cb["status"] = "failed";
        Json f = cb["failures"];
        f.push("no simulated cluster count reaches coverage 0.93");
        cb["failures"] = f;
    }
    methods["cluster_bootstrap_ci"] = cb;
    const Json w = record.isObject() && record["wilson_d4"].isObject() ? record["wilson_d4"] : Json::object();
    const double wc = w.contains("coverage") ? pyNumber(w["coverage"]) : std::nan("");
    const std::string flag = w.contains("flag") ? pyStr(w["flag"]) : "not simulated";
    Json notes = Json::object();
    notes["wilson_ci_clustered"] = "case-level Wilson on the D4 shape (80 cases in 8 clusters, ICC 0.3): coverage " + pyFormatFixed(wc, 3) + ", " +
                                   flag + "; use a cluster method for clustered units";
    Json nv = Json::array();
    for (const char* s : {"bca_ci", "newcombe intervals (risk_difference, paired_risk_difference)", "tost_proportions",
                          "tost_paired_proportions", "tost_correlation (Fisher z)", "participation ratio"})
        nv.push(s);
    notes["not_validated"] = nv;
    // MG-903/MG-904 functions that are not validated ids: proven by the parity oracle instead (spec Assumptions).
    Json ported = Json::object();
    const char* power = "governance.r6_stats_parity (power) and core.r7_stats_power";
    for (const char* fn : {"_wilcoxon_critical", "power_wilcoxon", "power_sign", "power_mcnemar", "power_tost", "power_binomial_less",
                           "binomial_mde", "wilson_halfwidth", "newcombe_halfwidth", "spearman_halfwidth", "retrodesign", "design_effect",
                           "effective_n", "n_for_power", "size_entry", "freeze_problem"})
        ported[fn] = power;
    for (const char* fn : {"validate_multiverse", "specification_curve", "curve_svg"})
        ported[fn] = "governance.r6_stats_parity (multiverse) and core.r7_stats_multiverse";
    notes["ported"] = ported;
    Json doc = Json::object();
    doc["schema"] = "mg.stats.validated_methods/1";
    doc["generated_by"] = "studio stats validate (never edited by hand)";
    doc["methods"] = methods;
    doc["deviations"] = deviations;
    doc["notes"] = notes;
    return doc;
}

}  // namespace mg::xstats
