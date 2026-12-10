// Sizing half-widths and the known-groups estimate of mg_oracle_stats_methods (MG-1083k). Standard C++20 only.
// Sources: Wilson 1927 (JASA 22:209-212); Newcombe 1998 (Stat Med 17:873-890, method 10); Fisher 1921 (Metron 1:3-32);
// Bonett and Wright 2000 (Psychometrika 65:23-28); Bamber 1975; Cliff 1993.
#include "sizing.h"

#include "association.h"

#include <cmath>
#include <cstdint>

namespace sm {

namespace {

// Wilson score limits at a planned proportion p (not necessarily k / n); exactly 0 at p = 0 and 1 at p = 1.
void plannedWilson(double n, double p, double z, double& low, double& high) {
    const double z2 = z * z;
    const double centre = p + z2 / (2.0 * n);
    const double half = z * std::sqrt(p * (1.0 - p) / n + z2 / (4.0 * n * n));
    const double denom = 1.0 + z2 / n;
    low = p == 0.0 ? 0.0 : (centre - half) / denom;
    high = p == 1.0 ? 1.0 : (centre + half) / denom;
}

}  // namespace

Result wilsonHalfwidth(double n, double p, double z) {
    Result r;
    r["value"] = num(z * std::sqrt(p * (1.0 - p) * n + z * z / 4.0) / (n + z * z));
    return r;
}

Result newcombeHalfwidth(double n1, double p1, double n2, double p2, double z) {
    double l1 = 0.0, u1 = 0.0, l2 = 0.0, u2 = 0.0;
    plannedWilson(n1, p1, z, l1, u1);
    plannedWilson(n2, p2, z, l2, u2);
    const double d = p1 - p2;
    const double low = d - std::sqrt((p1 - l1) * (p1 - l1) + (u2 - p2) * (u2 - p2));
    const double high = d + std::sqrt((u1 - p1) * (u1 - p1) + (p2 - l2) * (p2 - l2));
    Result r;
    r["value"] = num((high - low) / 2.0);
    return r;
}

Result spearmanHalfwidth(double n, double rho, double z) {
    Result r;
    if (n <= 3.0) {
        r["value"] = null();
        r["reason"] = text("n <= 3: no standard error (n - 3 is not positive)");
        return r;
    }
    if (std::fabs(rho) == 1.0) {
        r["value"] = null();
        r["reason"] = text("|rho| = 1: the Fisher transform is infinite");
        return r;
    }
    const double se = std::sqrt((1.0 + rho * rho / 2.0) / (n - 3.0));
    const double zr = std::atanh(rho);
    r["value"] = num((std::tanh(zr + z * se) - std::tanh(zr - z * se)) / 2.0);
    return r;
}

Result knownGroupsEstimate(const std::vector<std::vector<double>>& high, const std::vector<std::vector<double>>& low) {
    std::vector<double> h, l;
    for (const auto& s : high) h.insert(h.end(), s.begin(), s.end());
    for (const auto& s : low) l.insert(l.end(), s.begin(), s.end());
    const Result auc = mannWhitneyAuc(h, l);
    const Result delta = cliffsDelta(h, l);
    Result r;
    r["auc"] = auc.at("auc");
    r["cliffs_delta"] = delta.at("delta");
    r["n_high"] = integer(static_cast<std::int64_t>(h.size()));
    r["n_low"] = integer(static_cast<std::int64_t>(l.size()));
    r["n_units"] = integer(static_cast<std::int64_t>(h.size() + l.size()));
    if (h.empty() || l.empty()) r["reason"] = text("a pooled group is empty: no (high, low) pair");
    return r;
}

}  // namespace sm
