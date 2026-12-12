// Exact discrete distributions of mg_oracle_stats_methods (MG-1047): binomial and hypergeometric tails.
// Standard C++20 only; shares no code with the product.
#pragma once

#include <cstdint>
#include <vector>

namespace sm {

// Largest n for which every binomial coefficient C(n, k) and their sum 2^n fit in 64 bits (2^60 < 2^63).
constexpr int kExactCountMax = 60;

// C(n, k) for 0 <= k <= n <= kExactCountMax (Pascal's triangle in unsigned 64-bit integers).
std::uint64_t choose(int n, int k);

// Tail probabilities of X with P(X = x) proportional to weights[x] (x = lo .. lo + weights.size() - 1), observed x0:
// P(X >= x0), P(X <= x0) and the two-sided p of the method of small p-values (sum of P(X = x) <= P(X = x0) x
// (1 + 1e-7), R `binom.test` / `fisher.test` documentation; the factor is the convention of R, secondary).
struct Tails {
    double greater = 1.0;
    double less = 1.0;
    double twoSided = 1.0;
};

// Binomial(n, p0) at k. p0 = 1/2 with n <= kExactCountMax: integer counts divided once by 2^n (exact rationals).
// Otherwise the pmf by the multiplicative recurrence pmf(j + 1) = pmf(j) (n - j) / (j + 1) p0 / (1 - p0) in long double.
Tails binomialTails(int k, int n, double p0);

// Hypergeometric: the a cell of the 2x2 table [[a, b], [c, d]] given its margins (Fisher 1935; Agresti 2013 §3.5).
// Integer counts C(c1, x) C(n - c1, r1 - x) / C(n, r1) for n <= kExactCountMax, else the ratio recurrence in long double.
Tails hypergeometricTails(int a, int b, int c, int d);

}  // namespace sm
