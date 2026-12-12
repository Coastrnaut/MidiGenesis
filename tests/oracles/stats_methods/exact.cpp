// Exact binomial and hypergeometric tails of mg_oracle_stats_methods (MG-1047). Standard C++20 only.
#include "exact.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace sm {

namespace {

const std::array<std::array<std::uint64_t, kExactCountMax + 1>, kExactCountMax + 1>& pascal() {
    static const auto table = [] {
        std::array<std::array<std::uint64_t, kExactCountMax + 1>, kExactCountMax + 1> t{};
        for (int n = 0; n <= kExactCountMax; ++n) {
            t[n][0] = 1;
            for (int k = 1; k <= n; ++k) t[n][k] = t[n - 1][k - 1] + (k <= n - 1 ? t[n - 1][k] : 0);
        }
        return t;
    }();
    return table;
}

constexpr long double kSmallPFactor = 1.0L + 1e-7L;  // R convention, secondary (PROTOCOL.md Conventions)

// Tails from integer counts over a support, observed index i0, divided once by total.
Tails fromCounts(const std::vector<std::uint64_t>& counts, std::size_t i0, std::uint64_t total) {
    std::uint64_t ge = 0, le = 0, two = 0;
    const long double limit = static_cast<long double>(counts[i0]) * kSmallPFactor;
    for (std::size_t i = 0; i < counts.size(); ++i) {
        if (i >= i0) ge += counts[i];
        if (i <= i0) le += counts[i];
        if (static_cast<long double>(counts[i]) <= limit) two += counts[i];
    }
    const double t = static_cast<double>(total);
    Tails r;
    r.greater = static_cast<double>(ge) / t;
    r.less = static_cast<double>(le) / t;
    r.twoSided = std::min(1.0, static_cast<double>(two) / t);
    return r;
}

// Tails from (unnormalised) long double weights, observed index i0.
Tails fromWeights(const std::vector<long double>& w, std::size_t i0) {
    long double total = 0, ge = 0, le = 0, two = 0;
    const long double limit = w[i0] * kSmallPFactor;
    for (std::size_t i = 0; i < w.size(); ++i) {
        total += w[i];
        if (i >= i0) ge += w[i];
        if (i <= i0) le += w[i];
        if (w[i] <= limit) two += w[i];
    }
    Tails r;
    r.greater = std::min(1.0, static_cast<double>(ge / total));
    r.less = std::min(1.0, static_cast<double>(le / total));
    r.twoSided = std::min(1.0, static_cast<double>(two / total));
    return r;
}

}  // namespace

std::uint64_t choose(int n, int k) {
    if (n < 0 || n > kExactCountMax || k < 0 || k > n) throw std::out_of_range("choose");
    return pascal()[n][k];
}

Tails binomialTails(int k, int n, double p0) {
    if (n == 0) return Tails{};
    if (p0 == 0.5 && n <= kExactCountMax) {
        std::vector<std::uint64_t> counts(static_cast<std::size_t>(n) + 1);
        for (int j = 0; j <= n; ++j) counts[static_cast<std::size_t>(j)] = choose(n, j);
        return fromCounts(counts, static_cast<std::size_t>(k), std::uint64_t{1} << n);
    }
    std::vector<long double> pmf(static_cast<std::size_t>(n) + 1, 0.0L);
    if (p0 <= 0.0) {
        pmf[0] = 1.0L;
    } else if (p0 >= 1.0) {
        pmf[static_cast<std::size_t>(n)] = 1.0L;
    } else {
        const long double p = p0, q = 1.0L - p;
        pmf[0] = std::pow(q, static_cast<long double>(n));
        for (int j = 0; j < n; ++j)
            pmf[static_cast<std::size_t>(j) + 1] =
                pmf[static_cast<std::size_t>(j)] * static_cast<long double>(n - j) / static_cast<long double>(j + 1) * p / q;
    }
    return fromWeights(pmf, static_cast<std::size_t>(k));
}

Tails hypergeometricTails(int a, int b, int c, int d) {
    const int r1 = a + b, c1 = a + c, n = a + b + c + d;
    if (n == 0) return Tails{};
    const int lo = std::max(0, r1 + c1 - n), hi = std::min(r1, c1);
    const std::size_t i0 = static_cast<std::size_t>(a - lo);
    if (n <= kExactCountMax) {
        std::vector<std::uint64_t> counts;
        for (int x = lo; x <= hi; ++x) counts.push_back(choose(c1, x) * choose(n - c1, r1 - x));
        return fromCounts(counts, i0, choose(n, r1));
    }
    std::vector<long double> w;
    long double cur = 1.0L;
    for (int x = lo; x <= hi; ++x) {
        w.push_back(cur);
        cur = cur * static_cast<long double>(c1 - x) * static_cast<long double>(r1 - x) /
              (static_cast<long double>(x + 1) * static_cast<long double>(n - c1 - r1 + x + 1));
    }
    return fromWeights(w, i0);
}

}  // namespace sm
