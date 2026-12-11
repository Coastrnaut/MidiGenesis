// MG-900: the proportion part of scripts/experiments/stats.py, statement by statement (specs/900-*/research.md):
// wilson, clopper_pearson, binomial_exact with _tails, rule_of_three, mcnemar_exact, fisher_exact, risk_difference,
// paired_risk_difference (method 8), paired_risk_difference_m10 (method 10, MG-1129), mcnemar_odds_ratio,
// power_binomial_less and binomial_mde. Python integers go through PyInt (experiment_stats_int.cpp); float ** int
// through pymath::pow as CPython float_pow; sums over floats as CPython sum.
#include <algorithm>
#include <charconv>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/core/python_math.h"

namespace mg::xstats {

namespace {

double pyMin(double a, double b) { return b < a ? b : a; }
double pyMax(double a, double b) { return b > a ? b : a; }
constexpr double kInf = std::numeric_limits<double>::infinity();

// CPython float_pow for a finite float base and a non-negative int exponent.
double powInt(double x, std::int64_t i) {
    if (i == 0) return 1.0;
    if (x == 1.0) return 1.0;
    return pymath::pow(x, static_cast<double>(i));
}

std::uint32_t u32(std::int64_t v) { return static_cast<std::uint32_t>(v); }

// `_tails(probs, observed)` with probs[i] the probability of outcome lo + i, in ascending order (dict insertion order).
struct Tails {
    double two, greater, less;
};
Tails tails(const std::vector<double>& probs, std::int64_t lo, std::int64_t observed) {
    const double pObs = probs[static_cast<std::size_t>(observed - lo)];
    const double bound = pObs * (1 + 1e-7);
    std::vector<double> two, greater, less;
    for (std::size_t i = 0; i < probs.size(); ++i) {
        const std::int64_t x = lo + static_cast<std::int64_t>(i);
        if (probs[i] <= bound) two.push_back(probs[i]);
        if (x >= observed) greater.push_back(probs[i]);
        if (x <= observed) less.push_back(probs[i]);
    }
    return {pyMin(1.0, pySum(two)), pyMin(1.0, pySum(greater)), pyMin(1.0, pySum(less))};
}

}  // namespace

double pyRound6(double x) {
    if (!std::isfinite(x)) return x;
    char buf[400];
    const auto res = std::to_chars(buf, buf + sizeof buf, x, std::chars_format::fixed, 6);
    if (res.ec != std::errc()) throw std::runtime_error("pyRound6: format failed");
    double out = 0.0;
    std::from_chars(buf, res.ptr, out);
    // Python keeps the sign of a zero result (round(-1e-9, 6) is -0.0)
    if (out == 0.0) out = std::copysign(0.0, x);
    return out;
}

std::pair<double, double> wilson(std::int64_t k, std::int64_t n, double z) {
    if (n == 0) return {kNaN, kNaN};
    const double nf = static_cast<double>(n);
    const double p = static_cast<double>(k) / nf;
    const double d = 1 + z * z / nf;
    const double c = (p + z * z / static_cast<double>(2 * n)) / d;
    const double h = z * pymath::sqrt(p * (1 - p) / nf + z * z / static_cast<double>(4 * n * n)) / d;
    // MG-1048 PD-01/PD-01b (research rulings 2026-12-10 section 21): the score interval's limits at the boundary are
    // exact contract values, 0 at k = 0 and 1 at k = n (Wilson 1927; c - h is analytically 0 there, but c and h round
    // on different paths and leave a 1-ULP residue the clamp does not remove). Same rule as stats.py wilson().
    return {k == 0 ? 0.0 : pyMax(0.0, c - h), k == n ? 1.0 : pyMin(1.0, c + h)};
}

std::pair<double, double> clopperPearson(std::int64_t k, std::int64_t n, double level) {
    if (n <= 0) return {kNaN, kNaN};
    const double tail = (1.0 - level) / 2.0;
    auto solve = [tail](auto f, bool rising) {
        double lo = 0.0, hi = 1.0;
        for (int i = 0; i < 200; ++i) {
            const double mid = (lo + hi) / 2;
            if ((f(mid) < tail) == rising)
                lo = mid;
            else
                hi = mid;
        }
        return (lo + hi) / 2;
    };
    const double low = k <= 0 ? 0.0 : solve([&](double p) { return 1.0 - binomCdf(k - 1, n, p); }, true);
    const double high = k >= n ? 1.0 : solve([&](double p) { return binomCdf(k, n, p); }, false);
    return {low, high};
}

Json binomialExact(std::int64_t k, std::int64_t n, double p0) {
    Json out = Json::object();
    out["k"] = k;
    out["n"] = n;
    out["p0"] = p0;
    if (n <= 0 || !(0 <= k && k <= n)) {
        out["p_two_sided"] = kNaN;
        out["p_greater"] = kNaN;
        out["p_less"] = kNaN;
        out["reason"] = "no trials";
        return out;
    }
    std::vector<double> probs;
    probs.reserve(static_cast<std::size_t>(n + 1));
    PyInt c(1);  // comb(n, i), advanced exactly
    for (std::int64_t i = 0; i <= n; ++i) {
        if (i > 0) {
            c.mulSmall(u32(n - i + 1));
            c.divSmall(u32(i));
        }
        probs.push_back(c.toDouble() * powInt(p0, i) * powInt(1 - p0, n - i));
    }
    const Tails t = tails(probs, 0, k);
    out["p_two_sided"] = t.two;
    out["p_greater"] = t.greater;
    out["p_less"] = t.less;
    return out;
}

Json ruleOfThree(std::int64_t events, std::int64_t n) {
    Json out = Json::object();
    if (n <= 0) {
        out["upper"] = kNaN;
        out["n"] = n;
        out["reason"] = "no units";
        return out;
    }
    if (events) {
        out["upper"] = kNaN;
        out["n"] = n;
        out["reason"] = "not applicable: events observed";
        return out;
    }
    out["upper"] = 3.0 / static_cast<double>(n);
    out["n"] = n;
    return out;
}

double mcnemarExact(std::int64_t b, std::int64_t c, const std::string& alternative) {
    const std::int64_t n = b + c;
    if (n == 0) return 1.0;
    auto tailSum = [n](std::int64_t from, std::int64_t to) {  // sum(comb(n, i) for i in range(from, to + 1))
        PyInt s;
        PyInt cur = PyInt::comb(u32(n), u32(from));
        for (std::int64_t i = from; i <= to; ++i) {
            if (i > from) {
                cur.mulSmall(u32(n - i + 1));
                cur.divSmall(u32(i));
            }
            s += cur;
        }
        return s;
    };
    const PyInt denom = PyInt::pow2(u32(n));
    if (alternative == "greater") return PyInt::trueDivide(tailSum(b, n), denom);
    if (alternative == "less") return PyInt::trueDivide(tailSum(0, b), denom);
    const double tail = PyInt::trueDivide(tailSum(0, b < c ? b : c), denom);
    return pyMin(1.0, 2 * tail);
}

Json fisherExact(std::int64_t a, std::int64_t b, std::int64_t c, std::int64_t d) {
    const std::int64_t r1 = a + b, c1 = a + c, n = a + b + c + d;
    const PyInt total = PyInt::comb(u32(n), u32(c1));
    const std::int64_t lo = std::max<std::int64_t>(0, c1 - (n - r1)), hi = std::min(r1, c1);
    std::vector<double> probs;
    // comb(r1, x) rises with x; comb(n - r1, c1 - x) is stepped down from j = c1 - lo
    PyInt left = PyInt::comb(u32(r1), u32(lo));
    const std::int64_t m = n - r1;
    PyInt right = PyInt::comb(u32(m), u32(c1 - lo));
    for (std::int64_t x = lo; x <= hi; ++x) {
        if (x > lo) {
            left.mulSmall(u32(r1 - x + 1));
            left.divSmall(u32(x));
            const std::int64_t j = c1 - x;  // C(m, j) = C(m, j + 1) * (j + 1) / (m - j)
            right.mulSmall(u32(j + 1));
            right.divSmall(u32(m - j));
        }
        probs.push_back(PyInt::trueDivide(left * right, total));
    }
    const Tails t = tails(probs, lo, a);
    Json out = Json::object();
    Json table = Json::array();
    Json row1 = Json::array(), row2 = Json::array();
    row1.push(a);
    row1.push(b);
    row2.push(c);
    row2.push(d);
    table.push(row1);
    table.push(row2);
    out["table"] = table;
    out["p_two_sided"] = t.two;
    out["p_greater"] = t.greater;
    out["p_less"] = t.less;
    return out;
}

Json riskDifference(std::int64_t k1, std::int64_t n1, std::int64_t k2, std::int64_t n2, double level) {
    const std::string method = "newcombe_hybrid_score";
    if (n1 <= 0 || n2 <= 0) {
        Json extra = Json::object();
        extra["reason"] = "an arm is empty";
        return effectRow("risk_difference", kNaN, kNaN, kNaN, method, n1 + n2, n1 + n2, 0, level, extra);
    }
    const double z = zOf(level);
    const double p1 = static_cast<double>(k1) / static_cast<double>(n1), p2 = static_cast<double>(k2) / static_cast<double>(n2);
    const auto [l1, u1] = wilson(k1, n1, z);
    const auto [l2, u2] = wilson(k2, n2, z);
    const double d = p1 - p2;
    const double lo = d - pymath::sqrt(powInt(p1 - l1, 2) + powInt(u2 - p2, 2));
    const double hi = d + pymath::sqrt(powInt(u1 - p1, 2) + powInt(p2 - l2, 2));
    Json extra = Json::object();
    extra["n_1"] = n1;
    extra["n_2"] = n2;
    return effectRow("risk_difference", d, lo, hi, method, n1 + n2, n1 + n2, 0, level, extra);
}

namespace {
// Newcombe 1998 (Stat Med 17:2635-2650, p. 2639) paired score interval. corrected = false is method 8 (plain phi,
// stats.py paired_risk_difference, id newcombe_paired_score); corrected = true is method 10 (phi numerator
// max(ad - bc - n/2, 0) when ad > bc, stats.py paired_risk_difference_m10). MG-1129.
Json newcombePaired(std::int64_t a, std::int64_t b, std::int64_t c, std::int64_t d, double level, bool corrected) {
    const std::string method = corrected ? "newcombe_paired_score_m10" : "newcombe_paired_score";
    const std::int64_t n = a + b + c + d;
    if (n <= 0) {
        Json extra = Json::object();
        extra["reason"] = "no pairs";
        return effectRow("paired_risk_difference", kNaN, kNaN, kNaN, method, 0, 0, 0, level, extra);
    }
    const double z = zOf(level);
    const double nf = static_cast<double>(n);
    const double p1 = static_cast<double>(a + b) / nf, p2 = static_cast<double>(a + c) / nf;
    const auto [l1, u1] = wilson(a + b, n, z);
    const auto [l2, u2] = wilson(a + c, n, z);
    const double den = static_cast<double>(a + b) * static_cast<double>(c + d) * static_cast<double>(a + c) * static_cast<double>(b + d);
    double num = static_cast<double>(a * d - b * c);
    if (corrected && num > 0) num = pyMax(num - nf / 2, 0.0);
    const double phi = den > 0 ? num / pymath::sqrt(den) : 0.0;
    const double diff = p1 - p2;
    const double dl1 = p1 - l1, du1 = u1 - p1, dl2 = p2 - l2, du2 = u2 - p2;
    const double lo = diff - pymath::sqrt(pyMax(0.0, powInt(dl1, 2) - 2 * phi * dl1 * du2 + powInt(du2, 2)));
    const double hi = diff + pymath::sqrt(pyMax(0.0, powInt(du1, 2) - 2 * phi * du1 * dl2 + powInt(dl2, 2)));
    Json extra = Json::object();
    extra["phi"] = phi;
    extra["discordant"] = b + c;
    return effectRow("paired_risk_difference", diff, pyMax(-1.0, lo), pyMin(1.0, hi), method, n, n, 0, level, extra);
}
}  // namespace

Json pairedRiskDifference(std::int64_t a, std::int64_t b, std::int64_t c, std::int64_t d, double level) {
    return newcombePaired(a, b, c, d, level, false);
}

Json pairedRiskDifferenceM10(std::int64_t a, std::int64_t b, std::int64_t c, std::int64_t d, double level) {
    return newcombePaired(a, b, c, d, level, true);
}

Json mcnemarOddsRatio(std::int64_t b, std::int64_t c, double level) {
    const std::string method = "clopper_pearson_exact (conditional on b + c)";
    const std::int64_t n = b + c;
    if (n <= 0) {
        Json extra = Json::object();
        extra["reason"] = "no discordant pairs (b = c = 0)";
        return effectRow("mcnemar_odds_ratio", kNaN, kNaN, kNaN, method, 0, 0, 0, level, extra);
    }
    const auto [lo, hi] = clopperPearson(b, n, level);
    const double est = c > 0 ? static_cast<double>(b) / static_cast<double>(c) : kInf;
    Json extra = Json::object();
    extra["b"] = b;
    extra["c"] = c;
    return effectRow("mcnemar_odds_ratio", est, lo / (1.0 - lo), hi < 1.0 ? hi / (1.0 - hi) : kInf, method, n, n, 0, level, extra);
}

double powerBinomialLess(std::int64_t n, double p1, double p0, double alpha) {
    std::int64_t kc = -1;
    while (kc + 1 <= n && binomCdf(kc + 1, n, p0) <= alpha) ++kc;
    return kc < 0 ? 0.0 : binomCdf(kc, n, p1);
}

double binomialMde(std::int64_t n, double p0, double alpha, double power) {
    if (n <= 0 || powerBinomialLess(n, 0.0, p0, alpha) < power) return kNaN;
    const double v = mde([&](double e) { return powerBinomialLess(n, p0 - e, p0, alpha); }, power, 0.0, p0, 1e-7);
    return std::isnan(v) ? kNaN : pyRound6(v);
}

}  // namespace mg::xstats
