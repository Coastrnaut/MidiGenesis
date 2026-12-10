// Permutation and power methods of mg_oracle_stats_methods (MG-1083k). Standard C++20 only.
// Sources: Fisher 1935, The Design of Experiments §21; Good 2005, Permutation, Parametric and Bootstrap Tests of
// Hypotheses, ch. 3; Miettinen 1968 (Biometrics 24:339-352); McNemar 1947; Agresti 2013 §11.1.
#include "permutation.h"

#include "proportion.h"

#include <cmath>
#include <cstddef>

namespace sm {

Result permutationTestExact(const std::vector<double>& diffs) {
    std::vector<double> nz;
    double total = 0.0, absTotal = 0.0;
    for (double d : diffs) {
        total += d;
        if (d != 0.0) {
            nz.push_back(d);
            absTotal += std::fabs(d);
        }
    }
    const std::size_t m = nz.size();
    double observed = 0.0;
    for (double d : nz) observed += d;
    const double target = std::fabs(observed) - 1e-9 * absTotal;
    const std::uint64_t vectors = std::uint64_t{1} << m;
    std::uint64_t hits = 0;
    for (std::uint64_t mask = 0; mask < vectors; ++mask) {
        double s = 0.0;
        for (std::size_t i = 0; i < m; ++i) s += ((mask >> i) & 1U) ? -nz[i] : nz[i];
        if (std::fabs(s) >= target) ++hits;
    }
    Result r;
    r["p_two_sided"] = num(static_cast<double>(hits) / static_cast<double>(vectors));
    r["n"] = integer(static_cast<std::int64_t>(diffs.size()));
    r["nonzero"] = integer(static_cast<std::int64_t>(m));
    r["mean"] = num(total / static_cast<double>(diffs.size()));
    return r;
}

namespace {

double choose(std::int64_t n, std::int64_t k) {
    double c = 1.0;
    for (std::int64_t i = 1; i <= k; ++i) c = c * static_cast<double>(n - k + i) / static_cast<double>(i);
    return c;
}

double power(double base, std::int64_t e) { return e == 0 ? 1.0 : std::pow(base, static_cast<double>(e)); }

}  // namespace

Result powerMcnemar(std::int64_t n, double pB, double pC, double alpha, const std::string& alternative) {
    const double rest = 1.0 - pB - pC;
    double total = 0.0;
    for (std::int64_t t = 0; t <= n; ++t) {
        // Rejection set of the exact McNemar test among the tables with t = B + C discordant pairs.
        std::vector<bool> reject(static_cast<std::size_t>(t) + 1);
        for (std::int64_t b = 0; b <= t; ++b)
            reject[static_cast<std::size_t>(b)] = exactMcnemar(b, t - b, alternative).at("p").num <= alpha;
        for (std::int64_t b = 0; b <= t; ++b) {
            if (!reject[static_cast<std::size_t>(b)]) continue;
            const std::int64_t c = t - b;
            total += choose(n, b) * choose(n - b, c) * power(pB, b) * power(pC, c) * power(rest, n - t);
        }
    }
    Result r;
    r["power"] = num(total);
    r["n"] = integer(n);
    return r;
}

}  // namespace sm
