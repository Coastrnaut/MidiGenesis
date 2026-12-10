// Association methods of mg_oracle_stats_methods (MG-1083j). Standard C++20 only.
// Sources: Spearman 1904 (Am J Psychol 15:72-101); Kendall and Gibbons 1990, Rank Correlation Methods, ch. 3 (mid-ranks);
// Mann and Whitney 1947 (Ann Math Statist 18:50-60) and Bamber 1975 (J Math Psychol 12:387-415, AUC with ties one half);
// Cliff 1993 (Psychol Bull 114:494-509); Student 1908 (Biometrika 6:1-25); Abramowitz and Stegun 1964, 26.7.1 (t tail
// through the incomplete beta) and 26.5.8 (continued fraction); Cohen 1960 (Educ Psychol Meas 20:37-46).
#include "association.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <numeric>

namespace sm {

namespace {

std::vector<double> midRanks(const std::vector<double>& v) {
    std::vector<std::size_t> order(v.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return v[a] < v[b]; });
    std::vector<double> rank(v.size());
    for (std::size_t i = 0; i < order.size();) {
        std::size_t j = i;
        while (j + 1 < order.size() && v[order[j + 1]] == v[order[i]]) ++j;
        const double r = (static_cast<double>(i) + static_cast<double>(j)) / 2.0 + 1.0;
        for (std::size_t k = i; k <= j; ++k) rank[order[k]] = r;
        i = j + 1;
    }
    return rank;
}

struct PairCounts {
    std::int64_t greater = 0, less = 0, ties = 0;
};

PairCounts countPairs(const std::vector<double>& high, const std::vector<double>& low) {
    PairCounts c;
    for (double h : high)
        for (double l : low) {
            if (h > l) ++c.greater;
            else if (h < l) ++c.less;
            else ++c.ties;
        }
    return c;
}

// Regularized incomplete beta I_x(a, b) by the modified Lentz continued fraction (A and S 26.5.8), switching to
// 1 - I_{1-x}(b, a) above x = (a + 1) / (a + b + 2). y = 1 - x is passed separately to avoid cancellation.
double betaCf(double a, double b, double x) {
    const double tiny = 1e-300;
    double c = 1.0, d = 1.0 - (a + b) * x / (a + 1.0);
    if (std::fabs(d) < tiny) d = tiny;
    d = 1.0 / d;
    double h = d;
    for (int m = 1; m <= 10000; ++m) {
        const double m2 = 2.0 * m;
        double aa = m * (b - m) * x / ((a + m2 - 1.0) * (a + m2));
        d = 1.0 + aa * d;
        if (std::fabs(d) < tiny) d = tiny;
        c = 1.0 + aa / c;
        if (std::fabs(c) < tiny) c = tiny;
        d = 1.0 / d;
        h *= d * c;
        aa = -(a + m) * (a + b + m) * x / ((a + m2) * (a + m2 + 1.0));
        d = 1.0 + aa * d;
        if (std::fabs(d) < tiny) d = tiny;
        c = 1.0 + aa / c;
        if (std::fabs(c) < tiny) c = tiny;
        d = 1.0 / d;
        const double del = d * c;
        h *= del;
        if (std::fabs(del - 1.0) < 1e-16) break;
    }
    return h;
}

double incompleteBeta(double a, double b, double x, double y) {
    if (x <= 0.0) return 0.0;
    if (y <= 0.0) return 1.0;
    const double front =
        std::exp(std::lgamma(a + b) - std::lgamma(a) - std::lgamma(b) + a * std::log(x) + b * std::log(y));
    if (x < (a + 1.0) / (a + b + 2.0)) return front * betaCf(a, b, x) / a;
    return 1.0 - front * betaCf(b, a, y) / b;
}

}  // namespace

double studentUpper(double t, double df) {
    // A and S 26.7.1: P(T > t) = I_{df / (df + t^2)}(df / 2, 1 / 2) / 2 for t >= 0.
    const double t2 = t * t;
    return 0.5 * incompleteBeta(df / 2.0, 0.5, df / (df + t2), t2 / (df + t2));
}

Result spearman(const std::vector<double>& x, const std::vector<double>& y) {
    const std::vector<double> rx = midRanks(x), ry = midRanks(y);
    const double n = static_cast<double>(x.size());
    double mx = 0.0, my = 0.0;
    for (std::size_t i = 0; i < rx.size(); ++i) {
        mx += rx[i];
        my += ry[i];
    }
    mx /= n;
    my /= n;
    double sxy = 0.0, sxx = 0.0, syy = 0.0;
    for (std::size_t i = 0; i < rx.size(); ++i) {
        sxy += (rx[i] - mx) * (ry[i] - my);
        sxx += (rx[i] - mx) * (rx[i] - mx);
        syy += (ry[i] - my) * (ry[i] - my);
    }
    Result r;
    r["n"] = integer(static_cast<std::int64_t>(x.size()));
    if (sxx == 0.0 || syy == 0.0) {
        r["rho"] = null();
        r["reason"] = text("a side is constant");
    } else {
        r["rho"] = num(sxy / std::sqrt(sxx * syy));
    }
    return r;
}

Result mannWhitneyAuc(const std::vector<double>& high, const std::vector<double>& low) {
    Result r;
    r["n_high"] = integer(static_cast<std::int64_t>(high.size()));
    r["n_low"] = integer(static_cast<std::int64_t>(low.size()));
    if (high.empty() || low.empty()) {
        r["auc"] = null();
        r["reason"] = text("a group is empty");
        return r;
    }
    const PairCounts c = countPairs(high, low);
    const double m = static_cast<double>(high.size()) * static_cast<double>(low.size());
    r["auc"] = num((static_cast<double>(c.greater) + static_cast<double>(c.ties) / 2.0) / m);
    return r;
}

Result cliffsDelta(const std::vector<double>& high, const std::vector<double>& low) {
    Result r;
    r["n_high"] = integer(static_cast<std::int64_t>(high.size()));
    r["n_low"] = integer(static_cast<std::int64_t>(low.size()));
    if (high.empty() || low.empty()) {
        r["delta"] = null();
        r["reason"] = text("a group is empty");
        return r;
    }
    const PairCounts c = countPairs(high, low);
    const double m = static_cast<double>(high.size()) * static_cast<double>(low.size());
    r["delta"] = num(static_cast<double>(c.greater - c.less) / m);
    return r;
}

Result clusterMeanT(const std::vector<std::vector<double>>& clusters, double mu) {
    std::vector<double> means;
    for (const auto& c : clusters) {
        double s = 0.0;
        for (double x : c) s += x;
        means.push_back(s / static_cast<double>(c.size()));
    }
    const double k = static_cast<double>(means.size());
    double mean = 0.0;
    for (double m : means) mean += m;
    mean /= k;
    Result r;
    r["clusters"] = integer(static_cast<std::int64_t>(means.size()));
    r["df"] = integer(static_cast<std::int64_t>(means.size()) - 1);
    r["mean"] = num(mean);
    auto undefined = [&](const char* why) {
        for (const char* f : {"t", "p_two_sided", "p_greater", "p_less"}) r[f] = null();
        r["reason"] = text(why);
    };
    if (means.size() < 2) {
        r["sd"] = null();
        undefined("fewer than 2 clusters");
        return r;
    }
    double ss = 0.0;
    for (double m : means) ss += (m - mean) * (m - mean);
    const double sd = std::sqrt(ss / (k - 1.0));
    r["sd"] = num(sd);
    if (sd == 0.0) {
        undefined("the cluster means do not vary");
        return r;
    }
    const double t = (mean - mu) / (sd / std::sqrt(k));
    const double up = studentUpper(std::fabs(t), k - 1.0);
    const double greater = t >= 0.0 ? up : 1.0 - up;
    r["t"] = num(t);
    r["p_greater"] = num(greater);
    r["p_less"] = num(1.0 - greater);
    r["p_two_sided"] = num(std::min(1.0, 2.0 * std::min(greater, 1.0 - greater)));
    return r;
}

Result cohenKappa(const std::vector<std::string>& rater1, const std::vector<std::string>& rater2) {
    const double n = static_cast<double>(rater1.size());
    std::map<std::string, std::int64_t> c1, c2;
    std::int64_t agree = 0;
    for (std::size_t i = 0; i < rater1.size(); ++i) {
        ++c1[rater1[i]];
        ++c2[rater2[i]];
        if (rater1[i] == rater2[i]) ++agree;
    }
    double pe = 0.0;
    for (const auto& [cat, a] : c1) {
        const auto it = c2.find(cat);
        if (it != c2.end()) pe += (static_cast<double>(a) / n) * (static_cast<double>(it->second) / n);
    }
    const double po = static_cast<double>(agree) / n;
    Result r;
    r["n"] = integer(static_cast<std::int64_t>(rater1.size()));
    r["po"] = num(po);
    r["pe"] = num(pe);
    if (pe == 1.0) {
        r["kappa"] = null();
        r["reason"] = text("expected agreement is 1 (one category)");
    } else {
        r["kappa"] = num((po - pe) / (1.0 - pe));
    }
    return r;
}

}  // namespace sm
