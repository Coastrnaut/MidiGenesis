#include "bca.h"

#include "bootstrap.h"
#include "normal.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace sm {

namespace {

Result fallback(double estimate, const std::vector<double>& means, double level, std::int64_t nonzero,
                const std::string& reason) {
    Result r = percentileInterval(estimate, means, level);
    r["z0"] = null();
    r["acceleration"] = null();
    r["nonzero"] = integer(nonzero);
    r["method"] = text("percentile_fallback");
    r["reason"] = text(reason);
    return r;
}

}  // namespace

Result bcaCi(const std::vector<double>& diffs, const std::vector<double>& means, double level) {
    const double estimate = meanOf(diffs);
    std::int64_t nonzero = 0;
    for (double d : diffs)
        if (d != 0.0) ++nonzero;
    if (nonzero < kBcaMinNonZero)
        return fallback(estimate, means, level, nonzero, "fewer than 20 non-zero differences");
    std::size_t below = 0;
    for (double m : means)
        if (m < estimate) ++below;
    if (below == 0 || below == means.size()) return fallback(estimate, means, level, nonzero, "z0 undefined");
    const double z0 = phiInv(static_cast<double>(below) / static_cast<double>(means.size()));

    // Jackknife: leave-one-out means theta_(i), their mean m, a = sum (m - t)^3 / (6 (sum (m - t)^2)^1.5).
    const std::size_t n = diffs.size();
    double total = 0.0;
    for (double d : diffs) total += d;
    std::vector<double> jack(n);
    for (std::size_t i = 0; i < n; ++i) jack[i] = (total - diffs[i]) / static_cast<double>(n - 1);
    const double jm = meanOf(jack);
    double s2 = 0.0, s3 = 0.0;
    for (double t : jack) {
        const double u = jm - t;
        s2 += u * u;
        s3 += u * u * u;
    }
    const double denom = 6.0 * std::pow(s2, 1.5);
    const double a = denom == 0.0 ? 0.0 : s3 / denom;

    const double alpha = 1.0 - level;
    auto adjusted = [&](double zk) { return phi(z0 + (z0 + zk) / (1.0 - a * (z0 + zk))); };
    const double a1 = adjusted(phiInv(alpha / 2.0));
    const double a2 = adjusted(phiInv(1.0 - alpha / 2.0));
    std::vector<double> sorted = means;
    std::sort(sorted.begin(), sorted.end());
    Result r;
    r["estimate"] = num(estimate);
    r["low"] = num(quantile7(sorted, a1));
    r["high"] = num(quantile7(sorted, a2));
    r["resamples"] = integer(static_cast<std::int64_t>(means.size()));
    r["z0"] = num(z0);
    r["acceleration"] = num(a);
    r["alpha_low"] = num(a1);
    r["alpha_high"] = num(a2);
    r["nonzero"] = integer(nonzero);
    r["method"] = text("bca");
    return r;
}

}  // namespace sm
