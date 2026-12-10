// Effect rows of mg_oracle_stats_methods (MG-1083j). Standard C++20 only.
// Sources: Breslow and Day 1980, Statistical Methods in Cancer Research I, §5.2 (conditional odds ratio of matched
// pairs); Agresti 2013 §11.1; Clopper and Pearson 1934; Newcombe 1998 (Stat Med 17:873-890, method 10); Wilson 1927;
// Kish 1965, Survey Sampling, §8.2 (design effect).
#include "effects.h"

#include "normal.h"
#include "paired.h"
#include "proportion.h"

#include <cmath>

namespace sm {

Result mcnemarOddsRatio(std::int64_t b, std::int64_t c, double level) {
    Result r;
    r["b"] = integer(b);
    r["c"] = integer(c);
    if (b + c == 0) {
        r["estimate"] = null();
        r["low"] = null();
        r["high"] = null();
        r["reason"] = text("b + c is 0 (no discordant pairs)");
        return r;
    }
    const Result cp = clopperPearsonCi(b, b + c, level);
    const double pl = cp.at("low").num, pu = cp.at("high").num;
    r["low"] = num(pl / (1.0 - pl));
    if (c == 0) {
        r["estimate"] = null();
        r["high"] = null();
        r["reason"] = text("c is 0 (infinite estimate and upper limit)");
        return r;
    }
    r["estimate"] = num(static_cast<double>(b) / static_cast<double>(c));
    r["high"] = num(pu / (1.0 - pu));
    return r;
}

Result newcombeUnpairedScore(std::int64_t k1, std::int64_t n1, std::int64_t k2, std::int64_t n2, double level) {
    Result r;
    if (n1 == 0 || n2 == 0) {
        r["estimate"] = null();
        r["low"] = null();
        r["high"] = null();
        r["reason"] = text("an arm is empty");
        return r;
    }
    const double z = level == 0.95 ? kZ975 : phiInv(1.0 - (1.0 - level) / 2.0);
    double l1 = 0.0, u1 = 0.0, l2 = 0.0, u2 = 0.0;
    wilsonLimits(k1, n1, z, l1, u1);
    wilsonLimits(k2, n2, z, l2, u2);
    const double p1 = static_cast<double>(k1) / static_cast<double>(n1);
    const double p2 = static_cast<double>(k2) / static_cast<double>(n2);
    const double d = p1 - p2;
    r["estimate"] = num(d);
    r["low"] = num(d - std::sqrt((p1 - l1) * (p1 - l1) + (u2 - p2) * (u2 - p2)));
    r["high"] = num(d + std::sqrt((u1 - p1) * (u1 - p1) + (p2 - l2) * (p2 - l2)));
    return r;
}

Result designEffect(double clusterSize, double icc) {
    Result r;
    r["value"] = num(1.0 + (clusterSize - 1.0) * icc);
    return r;
}

Result effectiveN(double units, double clusterSize, double icc) {
    Result r;
    r["value"] = num(units / (1.0 + (clusterSize - 1.0) * icc));
    return r;
}

}  // namespace sm
