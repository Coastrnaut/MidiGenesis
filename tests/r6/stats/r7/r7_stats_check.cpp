// Round 7 stats parity checks (MG-898..MG-902), Qt-free (mg_core_tests program r7_stats_check). Expected values come
// only from oracle pins (tests/r6/stats/r7/pins, written by make_pins.py from scripts/experiments/stats.py) and from
// the MG-721 reference files (tests/r6/stats/reference); nothing is computed by the code under test (T1).
//   r7_stats_check portable_math <pins dir>   core.r7_stats_portable_math
//   r7_stats_check python_rng <pins dir>      core.r7_stats_python_rng
//   r7_stats_check draw_order <pins dir>      core.r7_stats_draw_order
//   r7_stats_check paired <reference dir>     core.r7_stats_paired (MG-899)
//   r7_stats_check proportion <reference dir> core.r7_stats_proportion (MG-900; plus Python-integer rounding cases)
#include "mg_test_main.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <initializer_list>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/python_math.h"
#include "midigenesis/core/random.h"

namespace {

int failures = 0;
int checked = 0;
void expect(bool ok, const std::string& what) {
    ++checked;
    if (!ok) {
        ++failures;
        if (failures <= 20) std::fprintf(stderr, "MISMATCH %s\n", what.c_str());
    }
}

bool loadJson(const std::string& path, mg::Json& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    auto p = mg::Json::parse(ss.str());
    if (!p) return false;
    out = p.value();
    return true;
}

std::uint64_t bitsOf(double x) {
    std::uint64_t b;
    std::memcpy(&b, &x, 8);
    return b;
}
double fromHex(const std::string& h) {
    std::uint64_t b = std::stoull(h, nullptr, 16);
    double x;
    std::memcpy(&x, &b, 8);
    return x;
}
std::string hex(double x) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%016llx", static_cast<unsigned long long>(bitsOf(x)));
    return buf;
}

#if defined(_MSC_VER) && defined(_DLL)
constexpr bool kPrimaryPlatform = true;  // Windows x64 with the dynamic C runtime: the oracle's own library
#else
constexpr bool kPrimaryPlatform = false;
#endif

// Same arithmetic as make_pins.py argument().
double argument(const std::string& name, int i, double u) {
    if (name == "exp") return i % 2 == 0 ? -745.0 + u * 1455.0 : -10.0 + u * 20.0;
    if (name == "erfc") return i % 2 == 0 ? -6.0 + u * 34.0 : -3.0 + u * 6.0;
    switch (i % 4) {
        case 0: return u * 300.0;
        case 1: return 1.0 + std::floor(u * 170.0);
        case 2: return -50.0 + u * 50.0;
        default: return u * 0.001;
    }
}

int portableMath(const std::string& dir) {
    mg::Json m, s, r;
    if (!loadJson(dir + "/math.json", m) || !loadJson(dir + "/sum.json", s) || !loadJson(dir + "/repr.json", r)) {
        std::fprintf(stderr, "cannot read pins in %s\n", dir.c_str());
        return 3;
    }
    int libraryDiffs = 0;
    for (const char* name : {"exp", "erfc", "lgamma"}) {
        const auto& f = m["functions"][name];
        mg::RandomStream rng(static_cast<std::uint64_t>(f["seed"].asInt()));
        const auto& res = f["results"].asArray();
        for (int i = 0; i < static_cast<int>(res.size()); ++i) {
            const double x = argument(name, i, rng.uniform());
            const double got = std::string(name) == "exp" ? mg::pymath::exp(x) : std::string(name) == "erfc" ? mg::pymath::erfc(x) : mg::pymath::lgamma(x);
            const std::string want = res[static_cast<std::size_t>(i)].asString();
            if (want == "pole") {
                expect(std::isinf(got) && got > 0, std::string(name) + " pole at " + mg::xstats::pyRepr(x));
                continue;
            }
            const double w = fromHex(want);
            if (kPrimaryPlatform) {
                expect(bitsOf(got) == bitsOf(w), std::string(name) + "(" + mg::xstats::pyRepr(x) + ") = " + hex(got) + ", Python " + want);
            } else {  // Track B log/exp tolerance; every last-bit difference is counted as a library difference
                if (bitsOf(got) != bitsOf(w)) ++libraryDiffs;
                expect(std::fabs(got - w) <= 1e-7 * std::fmax(1.0, std::fabs(w)), std::string(name) + " outside the Track B tolerance");
            }
        }
    }
    for (const auto& c : s["cases"].asArray()) {
        std::vector<double> items;
        for (const auto& h : c["items"].asArray()) items.push_back(fromHex(h.asString()));
        expect(hex(mg::xstats::pySum(items)) == c["python_sum"].asString(), "pySum " + c["name"].asString());
        expect(hex(mg::xstats::plainSum(items)) == c["plain_sum"].asString(), "plainSum " + c["name"].asString());
    }
    for (const auto& c : r["cases"].asArray()) {
        const auto& a = c.asArray();
        const double x = fromHex(a[0].asString());
        expect(mg::xstats::pyRepr(x) == a[1].asString(), "repr " + a[1].asString() + " got " + mg::xstats::pyRepr(x));
        expect(mg::xstats::pyFormatG(x) == a[2].asString(), "format g " + a[2].asString() + " got " + mg::xstats::pyFormatG(x));
    }
    if (failures) {
        std::fprintf(stderr, "r7_stats_portable_math: %d of %d checks failed\n", failures, checked);
        return 1;
    }
    std::printf("r7_stats_portable_math: OK (%d checks%s)\n", checked,
                kPrimaryPlatform ? ", bit-identical to CPython" : (", " + std::to_string(libraryDiffs) + " library differences within Track B tolerance").c_str());
    return 0;
}

std::string digest(const std::vector<std::string>& lines) {
    std::string joined;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (i) joined += "\n";
        joined += lines[i];
    }
    return mg::sha256Hex(joined);
}

int pythonRng(const std::string& dir) {
    mg::Json p;
    if (!loadJson(dir + "/rng.json", p)) return 3;
    const int draws = static_cast<int>(p["draws"].asInt());
    for (const auto& sj : p["seeds"].asArray()) {
        const auto seed = static_cast<std::uint64_t>(sj.asInt());
        const auto& kinds = p["sequences"][std::to_string(seed)];
        for (const char* kind : {"random", "getrandbits32", "randbelow1000", "gauss"}) {
            mg::xstats::PyRandom r(seed);
            std::vector<std::string> lines;
            for (int i = 0; i < draws; ++i) {
                const std::string k = kind;
                if (k == "random") lines.push_back(mg::xstats::pyRepr(r.random()));
                else if (k == "getrandbits32") lines.push_back(std::to_string(r.getrandbits(32)));
                else if (k == "randbelow1000") lines.push_back(std::to_string(r.randbelow(1000)));
                else lines.push_back(mg::xstats::pyRepr(r.gauss(0.0, 1.0)));
            }
            const auto& want = kinds[kind];
            for (std::size_t i = 0; i < want["first"].size(); ++i)
                expect(lines[i] == want["first"].asArray()[i].asString(), std::string(kind) + " seed " + std::to_string(seed) + " draw " + std::to_string(i) + ": " + lines[i]);
            expect(digest(lines) == want["sha256"].asString(), std::string(kind) + " seed " + std::to_string(seed) + " sha256 of 10,000 draws");
        }
    }
    for (const auto& c : p["sample"].asArray()) {
        mg::xstats::PyRandom r(static_cast<std::uint64_t>(c["seed"].asInt()));
        const auto got = r.sampleIndices(static_cast<std::size_t>(c["n"].asInt()), static_cast<std::size_t>(c["k"].asInt()));
        const auto& want = c["result"].asArray();
        bool same = got.size() == want.size();
        for (std::size_t i = 0; same && i < got.size(); ++i) same = got[i] == static_cast<std::size_t>(want[i].asInt());
        expect(same, "sample n=" + std::to_string(c["n"].asInt()) + " k=" + std::to_string(c["k"].asInt()));
    }
    if (failures) {
        std::fprintf(stderr, "r7_stats_python_rng: %d of %d checks failed\n", failures, checked);
        return 1;
    }
    std::printf("r7_stats_python_rng: OK (%d checks, 12 sequences of %d draws equal to random.Random)\n", checked, draws);
    return 0;
}

std::vector<double> numbers(const mg::Json& a);

int drawOrder(const std::string& dir) {
    mg::Json p;
    if (!loadJson(dir + "/draw_order.json", p)) return 3;
    const auto seed = static_cast<std::uint64_t>(p["seed"].asInt());
    {  // percentile: repeated `_draw` over the units
        const auto& want = p["percentile"]["indices"].asArray();
        const std::size_t n = p["percentile"]["units"].size();
        std::vector<std::size_t> got;
        mg::RandomStream rng(seed);
        while (got.size() < want.size())
            for (auto i : mg::xstats::drawIndices(rng, n)) got.push_back(i);
        int bad = 0;
        for (std::size_t i = 0; i < want.size(); ++i) bad += got[i] != static_cast<std::size_t>(want[i].asInt());
        expect(bad == 0 && want.size() == 1000, "percentile draw order: " + std::to_string(bad) + " of " + std::to_string(want.size()) + " differ");
    }
    {  // cluster: two-stage, through the recorder
        const auto& want = p["cluster"]["draws"].asArray();
        std::vector<std::size_t> sizes;
        for (const auto& c : p["cluster"]["clusters"].asArray()) sizes.push_back(c.size());
        std::vector<std::pair<int, std::size_t>> got;
        mg::xstats::DrawRecordScope scope([&](int level, std::size_t idx) { got.emplace_back(level, idx); });
        mg::RandomStream rng(seed);
        while (got.size() < want.size()) mg::xstats::drawClusterUnits(rng, sizes);
        int bad = 0;
        for (std::size_t i = 0; i < want.size(); ++i)
            bad += got[i].first != want[i].asArray()[0].asInt() || got[i].second != static_cast<std::size_t>(want[i].asArray()[1].asInt());
        expect(bad == 0 && want.size() == 1000, "cluster draw order: " + std::to_string(bad) + " differ");
    }
    {  // permutation flips over the non-zero differences
        const auto& want = p["permutation"]["flips"].asArray();
        const std::size_t n = p["permutation"]["diffs"].size();
        mg::xstats::PyRandom rng(static_cast<std::uint64_t>(p["permutation"]["seed"].asInt()));
        std::vector<int> got;
        while (got.size() < want.size())
            for (bool f : mg::xstats::drawFlips(rng, n)) got.push_back(f ? 1 : 0);
        int bad = 0;
        for (std::size_t i = 0; i < want.size(); ++i) bad += got[i] != want[i].asInt();
        expect(bad == 0 && want.size() == 1000, "permutation flip order: " + std::to_string(bad) + " differ");
    }
    {  // MG-902: the same indices drawn inside the bootstrap functions themselves, and the BCa pin
        using namespace mg::xstats;
        const Statistic m = [](const std::vector<double>& v) { return mean(v); };
        const auto units = numbers(p["percentile"]["units"]);
        std::vector<std::vector<double>> clusters;
        for (const auto& c : p["cluster"]["clusters"].asArray()) clusters.push_back(numbers(c));
        const auto record = [&](const std::function<void()>& call) {
            std::vector<std::pair<int, std::size_t>> got;
            DrawRecordScope scope([&](int level, std::size_t idx) { got.emplace_back(level, idx); });
            call();
            return got;
        };
        const auto compareFlat = [&](const std::vector<std::pair<int, std::size_t>>& got, const mg::Json& want, const std::string& what) {
            int bad = got.size() < want.size() ? 1 : 0;
            for (std::size_t i = 0; !bad && i < want.size(); ++i) bad += got[i].second != static_cast<std::size_t>(want.asArray()[i].asInt());
            expect(bad == 0 && want.size() == 1000, what + " draw order inside the function differs from the stats.py pin");
        };
        compareFlat(record([&] { percentileBootstrapCi(units, m, 1000, seed, 0.95, "statistic"); }), p["percentile"]["indices"], "percentile_bootstrap_ci");
        compareFlat(record([&] { bcaCi(units, m, 1000, seed, 0.95, nullptr); }), p["bca"]["indices"], "bca_ci");
        const auto got = record([&] { clusterBootstrapCi(clusters, m, 1000, seed, 0.95, "statistic"); });
        const auto& want = p["cluster"]["draws"].asArray();
        int bad = got.size() < want.size() ? 1 : 0;
        for (std::size_t i = 0; !bad && i < want.size(); ++i)
            bad += got[i].first != want[i].asArray()[0].asInt() || got[i].second != static_cast<std::size_t>(want[i].asArray()[1].asInt());
        expect(bad == 0 && want.size() == 1000, "cluster_bootstrap_ci draw order inside the function differs from the stats.py pin");
    }
    if (failures) {
        std::fprintf(stderr, "r7_stats_draw_order: %d of %d checks failed\n", failures, checked);
        return 1;
    }
    std::printf("r7_stats_draw_order: OK (%d records of 1000 draws equal to stats.py)\n", checked);
    return 0;
}

// ---------------------------------------------------------------- MG-721 reference files (stats.py check_reference rule)
std::vector<double> numbers(const mg::Json& a) {
    std::vector<double> v;
    if (a.isArray())
        for (const auto& x : a.asArray()) v.push_back(mg::xstats::isPyNumber(x) ? mg::xstats::pyNumber(x) : std::nan(""));
    return v;
}

// stats.py `_close`: lists element-wise, null expected means undefined (NaN or null), otherwise |got - want| <= tol.
bool closeTo(const mg::Json& got, const mg::Json& want, double tol) {
    if (want.isArray()) {
        if (!got.isArray() || got.size() != want.size()) return false;
        for (std::size_t i = 0; i < want.size(); ++i)
            if (!closeTo(got.asArray()[i], want.asArray()[i], tol)) return false;
        return true;
    }
    const bool gotUndefined = got.isNull() || (got.isNumber() && std::isnan(got.asDouble()));
    if (want.isNull()) return gotUndefined;
    return !gotUndefined && (got.isNumber() || got.isBool()) && std::fabs(got.asDouble() - want.asDouble()) <= tol;
}

mg::Json fields(const mg::Json& r, std::initializer_list<const char*> names) {
    mg::Json o = mg::Json::object();
    for (const char* n : names) o[n] = r[n];
    return o;
}

// The REFERENCE_CALLS of the methods ported so far; returns null Json for an id not yet ported.
mg::Json referenceCall(const std::string& id, const mg::Json& a) {
    using namespace mg::xstats;
    if (id == "wilcoxon_signed_rank_exact") return fields(wilcoxonSignedRank(numbers(a["diffs"])), {"w_plus", "p_two_sided", "p_greater", "p_less"});
    if (id == "sign_test") return fields(signTest(numbers(a["diffs"])), {"n", "p_two_sided", "p_greater", "p_less"});
    if (id == "hodges_lehmann") {
        mg::Json o = mg::Json::object();
        o["estimate"] = hodgesLehmann(numbers(a["diffs"]), 1)["estimate"];
        return o;
    }
    if (id == "tost") return fields(tostPaired(numbers(a["diffs"]), pyNumber(a["margin"]), a["margin"].isInt()), {"p_lower", "p_upper", "p_tost", "interval90"});
    if (id == "permutation_test") {
        mg::Json o = mg::Json::object();
        o["p_two_sided"] = permutationTest(numbers(a["diffs"]))["p_two_sided"];
        return o;
    }
    if (id == "exact_mcnemar") {
        mg::Json o = mg::Json::object();
        o["p"] = mcnemarExact(a["b"].asInt(), a["c"].asInt(), a.contains("alternative") ? a["alternative"].asString() : "two-sided");
        return o;
    }
    if (id == "exact_binomial") return fields(binomialExact(a["k"].asInt(), a["n"].asInt(), pyNumber(a["p0"])), {"p_two_sided", "p_greater", "p_less"});
    if (id == "fisher_exact") {
        const auto& t = a["table"].asArray();
        return fields(fisherExact(t[0].asInt(), t[1].asInt(), t[2].asInt(), t[3].asInt()), {"p_two_sided", "p_greater", "p_less"});
    }
    if (id == "wilson_ci") {
        const auto w = wilson(a["k"].asInt(), a["n"].asInt());
        mg::Json o = mg::Json::object();
        o["low"] = w.first;
        o["high"] = w.second;
        return o;
    }
    if (id == "rule_of_three") {
        mg::Json o = mg::Json::object();
        o["upper"] = ruleOfThree(a["events"].asInt(), a["n"].asInt())["upper"];
        return o;
    }
    if (id == "spearman" || id == "kendall_tau_b" || id == "mann_whitney_auc") {
        mg::Json o = mg::Json::object();
        if (id == "spearman") o["rho"] = spearman(numbers(a["x"]), numbers(a["y"]));
        if (id == "kendall_tau_b") o["tau_b"] = kendallTauB(numbers(a["x"]), numbers(a["y"]));
        if (id == "mann_whitney_auc") o["auc"] = aucMannWhitney(numbers(a["high"]), numbers(a["low"]));
        return o;
    }
    if (id == "icc_oneway" || id == "cluster_mean_t") {
        std::vector<std::vector<double>> g;
        for (const auto& c : a[id == "icc_oneway" ? "groups" : "clusters"].asArray()) g.push_back(numbers(c));
        if (id == "cluster_mean_t") return fields(clusterMeanT(g, a.contains("mu") ? pyNumber(a["mu"]) : 0.0), {"t", "df", "p_two_sided", "p_greater", "p_less"});
        mg::Json o = mg::Json::object();
        o["icc"] = icc1(g, 1)["estimate"];
        return o;
    }
    if (id == "cohen_kappa") {
        const std::vector<mg::Json> r1(a["rater1"].asArray().begin(), a["rater1"].asArray().end());
        const std::vector<mg::Json> r2(a["rater2"].asArray().begin(), a["rater2"].asArray().end());
        mg::Json o = mg::Json::object();
        o["kappa"] = cohenKappa(r1, r2)["kappa"];
        return o;
    }
    if (id == "holm" || id == "bh_fdr") {
        std::vector<PCell> cells;
        const auto& ps = a["p"].asArray();
        for (std::size_t i = 0; i < ps.size(); ++i)
            cells.emplace_back(mg::Json(static_cast<std::int64_t>(i)), ps[i].isNull() ? std::nullopt : std::optional<double>(pyNumber(ps[i])));
        const bool isHolm = id == "holm";
        const char* key = isHolm ? "alpha" : "q";
        const double level = a.contains(key) ? pyNumber(a[key]) : 0.05;
        const mg::Json rows = isHolm ? holm(cells, level) : bh(cells, level);
        mg::Json o = mg::Json::object(), adj = mg::Json::array();
        std::int64_t rejected = 0;
        for (const auto& r : rows.asArray()) {
            adj.push(r["adjusted_p"]);
            rejected += r["rejected"].asBool() ? 1 : 0;
        }
        o["adjusted_p"] = adj;
        o["rejected"] = rejected;
        return o;
    }
    if (id == "percentile_bootstrap_ci" || id == "cluster_bootstrap_ci") {
        const Statistic m = [](const std::vector<double>& v) { return mean(v); };
        mg::Json row;
        if (id == "percentile_bootstrap_ci") {
            row = percentileBootstrapCi(numbers(a["units"]), m, kBootstrapResamples, kBootstrapSeed, 0.95, "statistic");
        } else {
            std::vector<std::vector<double>> cl;
            for (const auto& c : a["clusters"].asArray()) cl.push_back(numbers(c));
            row = clusterBootstrapCi(cl, m, kBootstrapResamples, kBootstrapSeed, 0.95, "statistic");
        }
        mg::Json o = mg::Json::object();
        o["estimate"] = row["estimate"];
        o["low"] = row["interval"].asArray()[0];
        o["high"] = row["interval"].asArray()[1];
        return o;
    }
    return mg::Json();
}

// Python-integer conversions against values fixed by IEEE 754 and exact arithmetic (not by the code under test).
void pyIntCases() {
    using mg::xstats::PyInt;
    expect(PyInt::comb(100, 50).toString() == "100891344545564193334812497256", "comb(100, 50) = " + PyInt::comb(100, 50).toString());
    expect(PyInt::comb(5, 7).isZero(), "comb(5, 7) = 0");
    PyInt t = PyInt::pow2(53);
    t += PyInt(1);
    expect(t.toDouble() == 9007199254740992.0, "float(2**53 + 1) rounds half to even");
    PyInt u = PyInt::pow2(53);
    u += PyInt(3);
    expect(u.toDouble() == 9007199254740996.0, "float(2**53 + 3) rounds half to even (up)");
    const PyInt big = PyInt::pow2(100);
    PyInt three = PyInt::pow2(100);
    three.mulSmall(3);
    expect(PyInt::trueDivide(big, three) == 1.0 / 3.0, "2**100 / (3 * 2**100) correctly rounded");
    PyInt seven = PyInt::pow2(90);
    seven.mulSmall(7);
    expect(PyInt::trueDivide(seven, three) == 7.0 / 3.0 / 1024.0, "7 * 2**90 / (3 * 2**100) correctly rounded");
    expect(PyInt::trueDivide(PyInt(1), PyInt::pow2(1074)) == std::ldexp(1.0, -1074), "1 / 2**1074 is the smallest subnormal");
    expect(PyInt::trueDivide(PyInt(1), PyInt::pow2(1075)) == 0.0, "1 / 2**1075 ties to even (0)");
    expect(PyInt::trueDivide(PyInt(3), PyInt::pow2(1076)) == std::ldexp(1.0, -1074), "3 / 2**1076 rounds up to the smallest subnormal");
    PyInt maxish = PyInt::pow2(1024);
    maxish -= PyInt::pow2(970);
    PyInt below = maxish;
    below -= PyInt(1);
    expect(below.toDouble() == std::ldexp(9007199254740991.0, 971), "float(2**1024 - 2**970 - 1) is the largest double");
    bool raised = false;
    try {
        (void)maxish.toDouble();
    } catch (const std::overflow_error&) {
        raised = true;
    }
    expect(raised, "float(2**1024 - 2**970) raises OverflowError (rounds to 2**1024)");
    raised = false;
    try {
        (void)PyInt::comb(1100, 550).toDouble();
    } catch (const std::overflow_error& e) {
        raised = std::string(e.what()) == "int too large to convert to float";
    }
    expect(raised, "float(comb(1100, 550)) raises 'int too large to convert to float'");
    // round(x, 6) values as CPython 3.12 prints them (the binary value decides, not the decimal literal)
    expect(mg::xstats::pyRound6(0.1234565) == 0.123456, "round(0.1234565, 6) = 0.123456");
    expect(mg::xstats::pyRound6(2.675e-6) == 3e-06, "round(2.675e-06, 6) = 3e-06");
    expect(mg::xstats::pyRound6(5e-07) == 0.0, "round(5e-07, 6) = 0.0 (5e-07 lies below the decimal tie in binary)");
}

int referenceFiles(const std::string& dir, std::initializer_list<const char*> ids, const char* label) {
    int cases = 0;
    for (const char* id : ids) {
        mg::Json doc;
        if (!loadJson(dir + "/" + id + ".json", doc)) {
            expect(false, std::string("cannot read reference ") + id);
            continue;
        }
        std::string fn;
        for (const auto& [mid, f] : mg::xstats::validatedMethods())
            if (mid == id) fn = f;
        expect(doc["id"].asString() == id && !fn.empty() && doc["function"].asString() == fn, std::string(id) + ": id or function differs from VALIDATED_METHODS");
        for (const auto& c : doc["cases"].asArray()) {
            ++cases;
            const std::string name = std::string(id) + "/" + c["name"].asString();
            mg::Json got;
            try {
                got = referenceCall(id, c["args"]);
            } catch (const std::exception& e) {
                expect(false, name + ": " + e.what());
                continue;
            }
            const double tol = c.contains("tolerance") ? c["tolerance"].asDouble() : mg::xstats::kToleranceClosed;
            for (const auto& [key, want] : c["expect"].asObject())
                expect(closeTo(got[key], want, tol), name + ": " + key + " = " + got[key].dump() + ", expected " + want.dump());
        }
    }
    if (failures) return 1;
    std::printf("%s: OK (%d reference cases, %d checks)\n", label, cases, checked);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r7_stats_check, int argc, char** argv) {
    if (argc >= 3) {
        const std::string mode = argv[1];
        if (mode == "portable_math") return portableMath(argv[2]);
        if (mode == "python_rng") return pythonRng(argv[2]);
        if (mode == "draw_order") return drawOrder(argv[2]);
        if (mode == "paired")  // MG-899
            return referenceFiles(argv[2], {"wilcoxon_signed_rank_exact", "sign_test", "permutation_test", "hodges_lehmann", "tost"}, "r7_stats_paired");
        if (mode == "proportion") {  // MG-900
            pyIntCases();
            return referenceFiles(argv[2], {"exact_mcnemar", "exact_binomial", "fisher_exact", "rule_of_three", "wilson_ci"}, "r7_stats_proportion");
        }
        if (mode == "adjust")  // MG-902
            return referenceFiles(argv[2], {"holm", "bh_fdr"}, "r7_stats_adjust");
        if (mode == "bootstrap")  // MG-902
            return referenceFiles(argv[2], {"percentile_bootstrap_ci", "cluster_bootstrap_ci"}, "r7_stats_bootstrap");
        if (mode == "association")  // MG-901
            return referenceFiles(argv[2], {"spearman", "kendall_tau_b", "icc_oneway", "mann_whitney_auc", "cohen_kappa", "cluster_mean_t"},
                                  "r7_stats_association");
    }
    std::fprintf(stderr, "usage: r7_stats_check portable_math|python_rng|draw_order <pins dir> | paired|proportion|association|adjust|bootstrap <reference dir>\n");
    return 2;
}
