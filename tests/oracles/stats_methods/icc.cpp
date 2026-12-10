#include "icc.h"

#include <cstdint>

namespace sm {

Result iccOneway(const std::vector<std::vector<double>>& groups) {
    const double k = static_cast<double>(groups.size());
    double total = 0.0, sumSq = 0.0;
    std::size_t count = 0;
    std::vector<double> means;
    for (const auto& g : groups) {
        double s = 0.0;
        for (double x : g) s += x;
        total += s;
        count += g.size();
        sumSq += static_cast<double>(g.size()) * static_cast<double>(g.size());
        means.push_back(s / static_cast<double>(g.size()));
    }
    const double n = static_cast<double>(count);
    const double grand = total / n;
    double ssb = 0.0, ssw = 0.0;
    for (std::size_t i = 0; i < groups.size(); ++i) {
        const double d = means[i] - grand;
        ssb += static_cast<double>(groups[i].size()) * d * d;
        for (double x : groups[i]) ssw += (x - means[i]) * (x - means[i]);
    }
    const double msb = ssb / (k - 1.0);
    const double msw = ssw / (n - k);
    const double n0 = (n - sumSq / n) / (k - 1.0);
    const double denom = msb + (n0 - 1.0) * msw;
    Result r;
    r["msb"] = num(msb);
    r["msw"] = num(msw);
    r["n0"] = num(n0);
    r["k"] = integer(static_cast<std::int64_t>(groups.size()));
    r["n"] = integer(static_cast<std::int64_t>(count));
    if (denom == 0.0) {
        r["icc"] = null();
        r["reason"] = text("MSB + (n0 - 1) MSW is 0");
    } else {
        r["icc"] = num((msb - msw) / denom);
    }
    return r;
}

}  // namespace sm
