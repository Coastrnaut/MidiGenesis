#include "normal.h"

#include <algorithm>
#include <cmath>

namespace sm {

double phi(double x) { return 0.5 * std::erfc(-x / std::sqrt(2.0)); }

double phiInv(double p) {
    double lo = -40.0, hi = 40.0;
    for (int i = 0; i < 200; ++i) {
        const double mid = 0.5 * (lo + hi);
        if (mid <= lo || mid >= hi) break;
        if (hi - lo <= 1e-15 * std::max(std::fabs(lo), std::fabs(hi))) break;
        if (phi(mid) < p) lo = mid;
        else hi = mid;
    }
    return 0.5 * (lo + hi);
}

}  // namespace sm
