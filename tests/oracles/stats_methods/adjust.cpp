// Holm and Benjamini-Hochberg adjustments (MG-1048). Holm 1979: adjusted p_(i) = max over j <= i of
// min(1, (m - j + 1) p_(j)). Benjamini and Hochberg 1995: adjusted p_(i) = min over j >= i of min(1, m p_(j) / j).
#include "adjust.h"

#include <algorithm>
#include <cstddef>
#include <numeric>

namespace sm {

namespace {

// Positions of p in ascending order, ties by original index.
std::vector<std::size_t> ascending(const std::vector<double>& p) {
    std::vector<std::size_t> order(p.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return p[a] < p[b]; });
    return order;
}

Result finish(const std::vector<double>& adjusted, double level) {
    std::int64_t rejected = 0;
    for (double a : adjusted)
        if (a <= level) ++rejected;
    Result r;
    r["adjusted_p"] = list(adjusted);
    r["rejected"] = integer(rejected);
    r["m"] = integer(static_cast<std::int64_t>(adjusted.size()));
    return r;
}

}  // namespace

Result holm(const std::vector<double>& p, double alpha, bool holmStep) {
    const std::size_t m = p.size();
    const std::vector<std::size_t> order = ascending(p);
    std::vector<double> adjusted(m, 0.0);
    double running = 0.0;
    for (std::size_t r = 0; r < m; ++r) {  // r is the 0-based rank, so the published multiplier m - i + 1 is m - r
        const std::size_t multiplier = holmStep ? m - r - 1 : m - r;
        const double v = std::min(1.0, static_cast<double>(multiplier) * p[order[r]]);
        running = std::max(running, v);
        adjusted[order[r]] = running;
    }
    return finish(adjusted, alpha);
}

Result bhFdr(const std::vector<double>& p, double q) {
    const std::size_t m = p.size();
    const std::vector<std::size_t> order = ascending(p);
    std::vector<double> adjusted(m, 0.0);
    double running = 1.0;
    for (std::size_t r = m; r-- > 0;) {  // rank j = r + 1, from the largest p down
        const double v = std::min(1.0, static_cast<double>(m) * p[order[r]] / static_cast<double>(r + 1));
        running = std::min(running, v);
        adjusted[order[r]] = running;
    }
    return finish(adjusted, q);
}

}  // namespace sm
