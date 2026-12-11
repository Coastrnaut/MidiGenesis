// Proportion methods of mg_oracle_stats_methods (MG-1047). Standard C++20 only.
// Sources: Wilson 1927; Clopper and Pearson 1934; Hanley and Lippman-Hand 1983 (rule of three); R `binom.test` and
// `fisher.test` documentation (method of small p-values); McNemar 1947 and Agresti 2013 §11.1; Fisher 1935 and Agresti
// 2013 §3.5; Newcombe 1998, Statistics in Medicine 17:2635-2650, method 10.
#include "proportion.h"

#include "exact.h"
#include "paired.h"

#include <algorithm>
#include <cmath>

namespace sm {

namespace {

void nullBounds(Result& r, const char* lowName, const char* highName) {
    r[lowName] = null();
    r[highName] = null();
    r["reason"] = text("n is 0");
}

// Binomial(n, p) tails P(X >= k) and P(X <= k) by the pmf recurrence in long double (Clopper-Pearson search).
long double tailGe(std::int64_t k, std::int64_t n, long double p) {
    const long double q = 1.0L - p;
    long double pmf = std::pow(q, static_cast<long double>(n)), sum = 0.0L;
    for (std::int64_t j = 0; j <= n; ++j) {
        if (j >= k) sum += pmf;
        pmf = pmf * static_cast<long double>(n - j) / static_cast<long double>(j + 1) * p / q;
    }
    return sum;
}

long double tailLe(std::int64_t k, std::int64_t n, long double p) {
    const long double q = 1.0L - p;
    long double pmf = std::pow(q, static_cast<long double>(n)), sum = 0.0L;
    for (std::int64_t j = 0; j <= k; ++j) {
        sum += pmf;
        pmf = pmf * static_cast<long double>(n - j) / static_cast<long double>(j + 1) * p / q;
    }
    return sum;
}

// Bisection on [0, 1] for f(p) = target, f monotone (increasing or decreasing), until the bracket is at most 1e-15
// relative wide or after 200 halvings.
template <class F>
double bisect(F f, long double target, bool increasing) {
    long double lo = 0.0L, hi = 1.0L;
    for (int i = 0; i < 200; ++i) {
        const long double mid = (lo + hi) / 2.0L;
        const bool below = f(mid) < target;
        if (below == increasing) lo = mid;
        else hi = mid;
        if (hi - lo <= 1e-15L * hi) break;
    }
    return static_cast<double>((lo + hi) / 2.0L);
}

}  // namespace

void wilsonLimits(std::int64_t k, std::int64_t n, double z, double& low, double& high) {
    const double nn = static_cast<double>(n);
    const double p = static_cast<double>(k) / nn;
    const double z2 = z * z;
    const double den = 1.0 + z2 / nn;
    const double centre = p + z2 / (2.0 * nn);
    const double half = z * std::sqrt(p * (1.0 - p) / nn + z2 / (4.0 * nn * nn));
    low = (k == 0) ? 0.0 : (centre - half) / den;
    high = (k == n) ? 1.0 : (centre + half) / den;
}

Result wilsonCi(std::int64_t k, std::int64_t n, double z) {
    Result r;
    if (n == 0) {
        nullBounds(r, "low", "high");
        return r;
    }
    double lo = 0.0, hi = 1.0;
    wilsonLimits(k, n, z, lo, hi);
    r["low"] = num(lo);
    r["high"] = num(hi);
    return r;
}

Result clopperPearsonCi(std::int64_t k, std::int64_t n, double level) {
    Result r;
    if (n == 0) {
        nullBounds(r, "low", "high");
        return r;
    }
    const long double a = (1.0L - static_cast<long double>(level)) / 2.0L;
    const double inv = 1.0 / static_cast<double>(n);
    double lo = 0.0, hi = 1.0;
    // Closed forms at the ends: P(X = 0 | p) = (1 - p)^n and P(X = n | p) = p^n.
    if (k == 0) hi = 1.0 - std::pow(static_cast<double>(a), inv);
    else if (k == n) lo = std::pow(static_cast<double>(a), inv);
    if (k > 0 && k < n) {
        lo = bisect([&](long double p) { return tailGe(k, n, p); }, a, true);
        hi = bisect([&](long double p) { return tailLe(k, n, p); }, a, false);
    }
    r["low"] = num(lo);
    r["high"] = num(hi);
    return r;
}

Result ruleOfThree(std::int64_t n) {
    Result r;
    if (n == 0) {
        r["upper"] = null();
        r["reason"] = text("n is 0");
    } else {
        r["upper"] = num(3.0 / static_cast<double>(n));
    }
    return r;
}

Result exactBinomial(std::int64_t k, std::int64_t n, double p0) {
    // MG-1048 PD-02 (research rulings 2026-12-10 section 21): no p value is defined without trials. Binomial(0, p0) is
    // a point mass, but the contract treats n = 0 as "no units", as wilson_ci, clopper_pearson_ci and rule_of_three do,
    // and a null p enters a multiplicity family only as a not-run member.
    if (n == 0) {
        Result r;
        r["p_greater"] = null();
        r["p_less"] = null();
        r["p_two_sided"] = null();
        r["reason"] = text("no trials");
        return r;
    }
    const Tails t = binomialTails(static_cast<int>(k), static_cast<int>(n), p0);
    Result r;
    r["p_greater"] = num(t.greater);
    r["p_less"] = num(t.less);
    r["p_two_sided"] = num(t.twoSided);
    return r;
}

Result exactMcnemar(std::int64_t b, std::int64_t c, const std::string& alternative) {
    // McNemar 1947 exact form: b of the b + c discordant pairs is Binomial(b + c, 1/2) under the null.
    const Tails t = binomialTails(static_cast<int>(b), static_cast<int>(b + c), 0.5);
    Result r;
    if (alternative == "greater") r["p"] = num(t.greater);
    else if (alternative == "less") r["p"] = num(t.less);
    else r["p"] = num(std::min(1.0, 2.0 * std::min(t.greater, t.less)));
    return r;
}

Result fisherExact(std::int64_t a, std::int64_t b, std::int64_t c, std::int64_t d) {
    const Tails t = hypergeometricTails(static_cast<int>(a), static_cast<int>(b), static_cast<int>(c), static_cast<int>(d));
    Result r;
    r["p_greater"] = num(t.greater);
    r["p_less"] = num(t.less);
    r["p_two_sided"] = num(t.twoSided);
    return r;
}

namespace {

// Newcombe 1998 (Stat Med 17:2635-2650), paired data, p. 2639. Cells e, f, g, h = a, b, c, d; theta = (b - c) / n;
// Wilson limits (l1, u1) of p1 = (a + b) / n and (l2, u2) of p2 = (a + c) / n with no continuity correction;
// low = theta - delta, high = theta + epsilon. Method 8: phi = (ad - bc) / sqrt((a+b)(c+d)(a+c)(b+d)). Method 10 (MG-1129,
// rulings 36): "as method 8 above, but with the numerator of phi replaced by max(eh - fg - n/2, 0) if eh > fg"; with
// eh <= fg the numerator is unchanged (negative phi used as computed). Both: phi = 0 when the margin product is 0.
Result newcombePaired(std::int64_t a, std::int64_t b, std::int64_t c, std::int64_t d, bool method10) {
    Result r;
    const std::int64_t n = a + b + c + d;
    if (n == 0) {
        r["diff"] = null();
        r["phi"] = null();
        nullBounds(r, "low", "high");
        return r;
    }
    const double nn = static_cast<double>(n);
    const double p1 = static_cast<double>(a + b) / nn, p2 = static_cast<double>(a + c) / nn;
    double l1 = 0, u1 = 1, l2 = 0, u2 = 1;
    wilsonLimits(a + b, n, kZ975, l1, u1);
    wilsonLimits(a + c, n, kZ975, l2, u2);
    const double product = static_cast<double>(a + b) * static_cast<double>(c + d) * static_cast<double>(a + c) *
                           static_cast<double>(b + d);
    // The numerator in exact integers: 2 (eh - fg) and, for method 10 with eh > fg, max(2 (eh - fg) - n, 0); halved last.
    std::int64_t twice = 2 * (a * d - b * c);
    if (method10 && twice > 0) twice = std::max<std::int64_t>(twice - n, 0);
    const double phi = product == 0.0 ? 0.0 : (static_cast<double>(twice) / 2.0) / std::sqrt(product);
    const double theta = static_cast<double>(b - c) / nn;
    const double x1 = p1 - l1, y2 = u2 - p2, x2 = u1 - p1, y1 = p2 - l2;
    // x^2 - 2 phi x y + y^2 is evaluated as (x - y)^2 + 2 (1 - phi) x y (the same polynomial): both terms are >= 0 for
    // x, y >= 0 and phi <= 1, so no cancellation below zero (the b = c = 0 golden has phi = 1).
    const double delta = std::sqrt((x1 - y2) * (x1 - y2) + 2.0 * (1.0 - phi) * x1 * y2);
    const double epsilon = std::sqrt((x2 - y1) * (x2 - y1) + 2.0 * (1.0 - phi) * x2 * y1);
    r["diff"] = num(theta);
    r["low"] = num(theta - delta);
    r["high"] = num(theta + epsilon);
    r["phi"] = num(phi);
    return r;
}

}  // namespace

Result newcombePairedScore(std::int64_t a, std::int64_t b, std::int64_t c, std::int64_t d) {
    return newcombePaired(a, b, c, d, true);
}

Result newcombePairedScoreM8(std::int64_t a, std::int64_t b, std::int64_t c, std::int64_t d) {
    return newcombePaired(a, b, c, d, false);
}

}  // namespace sm
