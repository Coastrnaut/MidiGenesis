// MG-285 paired statistics. See include/midigenesis/analysis/paired_stats.h. Pure C++20, no Qt, no network.
#include "midigenesis/analysis/paired_stats.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>

#include "midigenesis/core/random.h"

namespace mg::stats {

namespace {

// Signed-rank sums and doubled mid-ranks of the non-zero finite differences.
struct Ranked {
    std::vector<double> nonZero;
    std::vector<int> doubledRanks;   // 2 x mid-rank (integer)
    double wPlus = 0.0, wMinus = 0.0;
    int pairs = 0, zeros = 0;
    double tieCorrection = 0.0;      // sum over tie groups of (t^3 - t)
    bool ties = false;
};

Ranked rank(const std::vector<double>& diffs) {
    Ranked r;
    for (double d : diffs) {
        if (!std::isfinite(d)) continue;
        ++r.pairs;
        if (d == 0.0) ++r.zeros;
        else r.nonZero.push_back(d);
    }
    const std::size_t n = r.nonZero.size();
    std::vector<std::size_t> order(n);
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return std::abs(r.nonZero[a]) < std::abs(r.nonZero[b]); });
    r.doubledRanks.assign(n, 0);
    std::size_t i = 0;
    while (i < n) {
        std::size_t j = i;
        while (j + 1 < n && std::abs(r.nonZero[order[j + 1]]) == std::abs(r.nonZero[order[i]])) ++j;
        const int doubled = static_cast<int>((i + 1) + (j + 1));   // 2 x mid-rank of positions i+1..j+1
        const double t = static_cast<double>(j - i + 1);
        if (j > i) { r.ties = true; r.tieCorrection += t * t * t - t; }
        for (std::size_t k = i; k <= j; ++k) r.doubledRanks[order[k]] = doubled;
        i = j + 1;
    }
    for (std::size_t k = 0; k < n; ++k) {
        const double rk = r.doubledRanks[k] / 2.0;
        if (r.nonZero[k] > 0) r.wPlus += rk;
        else r.wMinus += rk;
    }
    return r;
}

double rankBiserialOf(const std::vector<double>& diffs) {
    const auto r = rank(diffs);
    const double s = r.wPlus + r.wMinus;
    return s > 0 ? (r.wPlus - r.wMinus) / s : 0.0;
}

}  // namespace

SignedRank wilcoxonSignedRank(const std::vector<double>& diffs) {
    const auto r = rank(diffs);
    SignedRank s;
    s.pairs = r.pairs;
    s.zeros = r.zeros;
    s.n = static_cast<int>(r.nonZero.size());
    s.wPlus = r.wPlus;
    s.wMinus = r.wMinus;
    s.ties = r.ties;
    if (s.n == 0) { s.pTwoSided = 1.0; s.minAttainableP = 1.0; return s; }
    if (s.n <= kExactLimit) {
        // Exact null distribution of 2 W+ given the observed doubled ranks: each sign is + with probability 1/2.
        int total = 0;
        for (int a : r.doubledRanks) total += a;
        std::vector<double> dp(static_cast<std::size_t>(total) + 1, 0.0), next;
        dp[0] = 1.0;
        int reach = 0;
        for (int a : r.doubledRanks) {
            next.assign(dp.size(), 0.0);
            for (int v = 0; v <= reach; ++v) {
                const double p = dp[static_cast<std::size_t>(v)];
                if (p == 0.0) continue;
                next[static_cast<std::size_t>(v)] += 0.5 * p;
                next[static_cast<std::size_t>(v + a)] += 0.5 * p;
            }
            reach += a;
            dp.swap(next);
        }
        const int w = static_cast<int>(std::lround(2.0 * r.wPlus));
        double le = 0.0, ge = 0.0;
        for (int v = 0; v <= total; ++v) {
            if (v <= w) le += dp[static_cast<std::size_t>(v)];
            if (v >= w) ge += dp[static_cast<std::size_t>(v)];
        }
        s.exact = true;
        s.pTwoSided = std::min(1.0, 2.0 * std::min(le, ge));
        s.minAttainableP = std::min(1.0, 2.0 * std::ldexp(1.0, -s.n));
    } else {
        const double n = s.n;
        const double mu = n * (n + 1) / 4.0;
        const double var = n * (n + 1) * (2 * n + 1) / 24.0 - r.tieCorrection / 48.0;
        const double dev = r.wPlus - mu;
        const double cc = dev > 0 ? 0.5 : (dev < 0 ? -0.5 : 0.0);
        const double z = var > 0 ? (dev - cc) / std::sqrt(var) : 0.0;
        s.exact = false;
        s.pTwoSided = std::min(1.0, std::erfc(std::abs(z) / std::sqrt(2.0)));
        s.minAttainableP = 0.0;
    }
    return s;
}

double rankBiserial(const SignedRank& s) {
    const double t = s.wPlus + s.wMinus;
    return t > 0 ? (s.wPlus - s.wMinus) / t : 0.0;
}

std::vector<HolmResult> holm(const std::vector<FamilyCell>& cells, double alpha) {
    const std::size_t m = cells.size();
    std::vector<HolmResult> out(m);
    for (std::size_t i = 0; i < m; ++i) {
        out[i].id = cells[i].id;
        out[i].run = cells[i].p.has_value();
        out[i].p = out[i].run ? std::clamp(*cells[i].p, 0.0, 1.0) : 1.0;
    }
    std::vector<std::size_t> order(m);
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return out[a].p < out[b].p; });
    double running = 0.0;
    bool stopped = false;
    for (std::size_t step = 0; step < m; ++step) {
        auto& c = out[order[step]];
        const double k = static_cast<double>(m - step);
        running = std::max(running, std::min(1.0, k * c.p));
        c.adjustedP = running;
        if (!stopped && c.run && c.p <= alpha / k) c.rejected = true;
        else stopped = true;
    }
    return out;
}

double quantile7(std::vector<double> v, double p) {
    if (v.empty()) return std::numeric_limits<double>::quiet_NaN();
    std::sort(v.begin(), v.end());
    const double h = (static_cast<double>(v.size()) - 1.0) * std::clamp(p, 0.0, 1.0);
    const auto lo = static_cast<std::size_t>(std::floor(h));
    const auto hi = std::min(lo + 1, v.size() - 1);
    return v[lo] + (h - static_cast<double>(lo)) * (v[hi] - v[lo]);
}

BootstrapInterval bootstrapRankBiserial(const std::vector<double>& diffs, int resamples, std::uint64_t seed, double level) {
    BootstrapInterval b;
    b.level = level;
    b.seed = seed;
    std::vector<double> d;
    for (double x : diffs) if (std::isfinite(x)) d.push_back(x);
    b.estimate = rankBiserialOf(d);
    if (d.empty() || resamples < 1) { b.low = b.high = b.estimate; return b; }
    RandomStream rng(seed);
    std::vector<double> rs;
    rs.reserve(static_cast<std::size_t>(resamples));
    std::vector<double> sample(d.size());
    const int last = static_cast<int>(d.size()) - 1;
    for (int k = 0; k < resamples; ++k) {
        bool anyNonZero = false;
        for (auto& x : sample) {
            x = d[static_cast<std::size_t>(rng.range(0, last))];
            anyNonZero = anyNonZero || x != 0.0;
        }
        if (!anyNonZero) ++b.degenerate;
        rs.push_back(rankBiserialOf(sample));
    }
    b.resamples = resamples;
    const double tail = (1.0 - level) / 2.0;
    b.low = quantile7(rs, tail);
    b.high = quantile7(rs, 1.0 - tail);
    return b;
}

double mean(const std::vector<double>& v) {
    if (v.empty()) return std::numeric_limits<double>::quiet_NaN();
    return std::accumulate(v.begin(), v.end(), 0.0) / static_cast<double>(v.size());
}

double median(const std::vector<double>& v) { return quantile7(v, 0.5); }

}  // namespace mg::stats
