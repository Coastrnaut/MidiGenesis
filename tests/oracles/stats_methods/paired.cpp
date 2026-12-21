// Paired exact methods of mg_oracle_stats_methods (MG-1047). Standard C++20 only.
// Sources: Wilcoxon 1945; Pratt 1959 (zero rule); Hollander, Wolfe and Chicken 2014 (HWC) §3.1 signed-rank test and
// two-sided convention, §3.2 Hodges-Lehmann estimate and large-sample interval, §3.4 sign test; Hodges and Lehmann 1963.
#include "paired.h"

#include "exact.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numeric>
#include <string>

namespace sm {

namespace {

// Doubled ranks of |values| (so mid-ranks are integers): a tie group occupying sorted positions i..j (0-based) gets
// (i + 1) + (j + 1). With ordinal = true (planted defect) every value gets 2 (position + 1) in order of appearance.
std::vector<std::int64_t> doubledRanks(const std::vector<double>& absValues, bool ordinal) {
    const std::size_t m = absValues.size();
    std::vector<std::size_t> order(m);
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](std::size_t x, std::size_t y) { return absValues[x] < absValues[y]; });
    std::vector<std::int64_t> r(m, 0);
    std::size_t i = 0;
    while (i < m) {
        std::size_t j = i;
        while (j + 1 < m && absValues[order[j + 1]] == absValues[order[i]]) ++j;
        for (std::size_t t = i; t <= j; ++t)
            r[order[t]] = ordinal ? static_cast<std::int64_t>(2 * (t + 1)) : static_cast<std::int64_t>(i + 1 + j + 1);
        i = j + 1;
    }
    return r;
}

// Full enumeration of all 2^m sign vectors in Gray-code order (one rank added or removed per step): counts of
// W2 >= w2 and W2 <= w2, where W2 is the doubled positive rank sum.
void enumerate(const std::vector<std::int64_t>& ranks2, std::int64_t w2, std::uint64_t& ge, std::uint64_t& le) {
    const std::size_t m = ranks2.size();
    const std::uint64_t total = std::uint64_t{1} << m;
    std::int64_t sum = 0;
    ge = (sum >= w2) ? 1 : 0;
    le = (sum <= w2) ? 1 : 0;
    std::uint64_t gray = 0;
    for (std::uint64_t step = 1; step < total; ++step) {
        const std::uint64_t next = step ^ (step >> 1);
        const std::uint64_t flipped = next ^ gray;
        std::size_t bit = 0;
        while (((flipped >> bit) & 1u) == 0) ++bit;
        sum += (next & flipped) ? ranks2[bit] : -ranks2[bit];
        gray = next;
        if (sum >= w2) ++ge;
        if (sum <= w2) ++le;
    }
}

// Polynomial method (research protocol review S2): coefficient s of prod_r (1 + x^(r2)) / 2 is P(W2 = s) under the
// null; each factor is applied by one shifted add, in double.
void polynomial(const std::vector<std::int64_t>& ranks2, std::int64_t w2, double& pGreater, double& pLess) {
    const std::int64_t total = std::accumulate(ranks2.begin(), ranks2.end(), std::int64_t{0});
    std::vector<double> c(static_cast<std::size_t>(total) + 1, 0.0);
    c[0] = 1.0;
    std::int64_t top = 0;
    for (std::int64_t r : ranks2) {
        top += r;
        for (std::int64_t s = top; s >= r; --s)
            c[static_cast<std::size_t>(s)] = (c[static_cast<std::size_t>(s)] + c[static_cast<std::size_t>(s - r)]) * 0.5;
        for (std::int64_t s = std::min(r - 1, top); s >= 0; --s) c[static_cast<std::size_t>(s)] *= 0.5;
    }
    double ge = 0.0, le = 0.0;
    for (std::int64_t s = 0; s <= total; ++s) {
        if (s >= w2) ge += c[static_cast<std::size_t>(s)];
        if (s <= w2) le += c[static_cast<std::size_t>(s)];
    }
    pGreater = std::min(1.0, ge);
    pLess = std::min(1.0, le);
}

std::vector<double> walshSorted(const std::vector<double>& d) {
    std::vector<double> w;
    w.reserve(d.size() * (d.size() + 1) / 2);
    for (std::size_t i = 0; i < d.size(); ++i)
        for (std::size_t j = i; j < d.size(); ++j) w.push_back((d[i] + d[j]) / 2.0);
    std::sort(w.begin(), w.end());
    return w;
}

double median(const std::vector<double>& w) {
    const std::size_t m = w.size();
    return (m % 2 == 1) ? w[m / 2] : (w[m / 2 - 1] + w[m / 2]) / 2.0;
}

}  // namespace

Result wilcoxonSignedRankExact(const std::vector<double>& diffs, ZeroRule rule, WilcoxonAlgorithm algorithm,
                               bool tiesOrdinal) {
    // Wilcox rule: zeros dropped before ranking. Pratt rule: zeros ranked, then left out of the sum and the sign vectors.
    std::vector<double> ranked;
    for (double x : diffs)
        if (rule == ZeroRule::Pratt || x != 0.0) ranked.push_back(x);
    std::vector<double> absValues;
    for (double x : ranked) absValues.push_back(std::fabs(x));
    const std::vector<std::int64_t> all = doubledRanks(absValues, tiesOrdinal);
    std::vector<std::int64_t> ranks2;
    std::int64_t w2 = 0;
    for (std::size_t i = 0; i < ranked.size(); ++i) {
        if (ranked[i] == 0.0) continue;
        ranks2.push_back(all[i]);
        if (ranked[i] > 0.0) w2 += all[i];
    }
    const int m = static_cast<int>(ranks2.size());
    if (m > kNonZeroMax) throw Refusal("diffs", "more than 500 non-zero differences");
    const bool enumerated = algorithm == WilcoxonAlgorithm::Auto && m <= kEnumerationMax;
    double pGreater = 1.0, pLess = 1.0;
    if (enumerated) {
        std::uint64_t ge = 0, le = 0;
        enumerate(ranks2, w2, ge, le);
        pGreater = std::ldexp(static_cast<double>(ge), -m);
        pLess = std::ldexp(static_cast<double>(le), -m);
    } else {
        polynomial(ranks2, w2, pGreater, pLess);
    }
    Result r;
    r["n"] = integer(m);
    r["w_plus"] = num(static_cast<double>(w2) / 2.0);
    r["p_greater"] = num(pGreater);
    r["p_less"] = num(pLess);
    r["p_two_sided"] = num(std::min(1.0, 2.0 * std::min(pGreater, pLess)));  // HWC 2014 §3.1
    r["algorithm"] = text(enumerated ? "enumeration" : "polynomial");
    return r;
}

Result rankBiserial(const std::vector<double>& diffs, ZeroRule rule) {
    // Separate from the test above: its own pass over the doubled ranks, positive and negative sums kept apart.
    std::vector<double> kept;
    for (double x : diffs)
        if (rule == ZeroRule::Pratt || x != 0.0) kept.push_back(x);
    std::vector<double> absValues;
    for (double x : kept) absValues.push_back(std::fabs(x));
    const std::vector<std::int64_t> ranks2 = doubledRanks(absValues, false);
    std::int64_t plus2 = 0, minus2 = 0;
    for (std::size_t i = 0; i < kept.size(); ++i) {
        if (kept[i] > 0.0) plus2 += ranks2[i];
        if (kept[i] < 0.0) minus2 += ranks2[i];
    }
    Result r;
    r["w_plus"] = num(static_cast<double>(plus2) / 2.0);
    r["w_minus"] = num(static_cast<double>(minus2) / 2.0);
    if (plus2 + minus2 == 0) {
        r["rank_biserial"] = null();
        r["reason"] = text("no non-zero differences");
    } else {
        r["rank_biserial"] = num(static_cast<double>(plus2 - minus2) / static_cast<double>(plus2 + minus2));
    }
    return r;
}

Result signTest(const std::vector<double>& diffs) {
    int pos = 0, neg = 0, zeros = 0;
    for (double x : diffs) {
        if (x > 0.0) ++pos;
        else if (x < 0.0) ++neg;
        else ++zeros;
    }
    const int n = pos + neg;
    double pGreater = 1.0, pLess = 1.0;
    if (n > 0 && n <= kExactCountMax) {
        std::uint64_t ge = 0, le = 0;
        for (int k = 0; k <= n; ++k) {
            if (k >= pos) ge += choose(n, k);
            if (k <= pos) le += choose(n, k);
        }
        pGreater = std::ldexp(static_cast<double>(ge), -n);
        pLess = std::ldexp(static_cast<double>(le), -n);
    } else if (n > kExactCountMax) {
        const Tails t = binomialTails(pos, n, 0.5);
        pGreater = t.greater;
        pLess = t.less;
    }
    Result r;
    r["n"] = integer(n);
    r["positive"] = integer(pos);
    r["negative"] = integer(neg);
    r["zeros"] = integer(zeros);
    r["p_greater"] = num(pGreater);
    r["p_less"] = num(pLess);
    r["p_two_sided"] = num(std::min(1.0, 2.0 * std::min(pGreater, pLess)));
    return r;
}

Result hodgesLehmann(const std::vector<double>& diffs) {
    const std::vector<double> w = walshSorted(diffs);
    Result r;
    r["walsh_count"] = integer(static_cast<std::int64_t>(w.size()));
    if (w.empty()) {
        r["estimate"] = null();
        r["reason"] = text("n is 0");
    } else {
        r["estimate"] = num(median(w));
    }
    return r;
}

Result hodgesLehmannCi(const std::vector<double>& diffs) {
    // HWC 2014 §3.2, large-sample approximation: C = floor(n(n+1)/4 - z sqrt(n(n+1)(2n+1)/24) + 0.5), no tie correction;
    // bounds are the Walsh order statistics W_(C) and W_(M + 1 - C) (1-based).
    const std::vector<double> w = walshSorted(diffs);
    const double n = static_cast<double>(diffs.size());
    const double t = n * (n + 1.0) / 4.0 - kZ975 * std::sqrt(n * (n + 1.0) * (2.0 * n + 1.0) / 24.0) + 0.5;
    const std::int64_t c = static_cast<std::int64_t>(std::floor(t));
    const std::int64_t mCount = static_cast<std::int64_t>(w.size());
    Result r;
    r["walsh_count"] = integer(mCount);
    r["c"] = integer(c);
    if (w.empty()) {
        r["estimate"] = null();
    } else {
        r["estimate"] = num(median(w));
    }
    if (c < 1) {
        r["low"] = null();
        r["high"] = null();
        r["reason"] = text(w.empty() ? "n is 0" : "C is below 1: too few differences for level 0.95");
    } else {
        r["low"] = num(w[static_cast<std::size_t>(c - 1)]);
        r["high"] = num(w[static_cast<std::size_t>(mCount - c)]);
    }
    return r;
}

}  // namespace sm
