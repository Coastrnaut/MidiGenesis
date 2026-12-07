// MG-899 (Round 7 G7a): paired tests and effects of the stats.py C++ port: the shared numerics (quantile7, mean, _phi,
// _binom_cdf, effect_row), the bootstrap engine (_boot_values, percentile and cluster intervals), the Wilcoxon signed-rank
// test (wilcox and pratt zeros, exact up to EXACT_LIMIT, normal approximation above), the sign and sign-flip permutation
// tests, the Hodges-Lehmann shift (bootstrap and exact interval), the paired TOST and power_wilcoxon with its MDE search.
// Every function follows its stats.py namesake operation by operation (same order of additions, same comparisons, CPython
// sum() where stats.py calls sum(), Python min/max argument order), so the results carry the same bits on the primary
// platform. Qt-free, network-free (mg_core).
#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>
#include <stdexcept>
#include <utility>

#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/core/python_math.h"

namespace mg::xstats {

namespace {

// Python's min(a, b) and max(a, b): the first argument unless the second compares strictly smaller (larger).
double pyMin(double a, double b) { return b < a ? b : a; }
double pyMax(double a, double b) { return b > a ? b : a; }

std::vector<std::size_t> orderByAbs(const std::vector<double>& v) {  // sorted(range(n), key=abs(v[i])): stable
    std::vector<std::size_t> order(v.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return std::fabs(v[a]) < std::fabs(v[b]); });
    return order;
}

}  // namespace

// ---------------------------------------------------------------- shared numerics
double quantile7(std::vector<double> values, double p) {
    std::stable_sort(values.begin(), values.end());
    if (values.empty()) return kNaN;
    const double clamped = pyMin(1.0, pyMax(0.0, p));
    const double h = (static_cast<double>(values.size()) - 1.0) * clamped;
    const auto lo = static_cast<std::size_t>(std::floor(h));
    const std::size_t hi = std::min(lo + 1, values.size() - 1);
    return values[lo] + (h - static_cast<double>(lo)) * (values[hi] - values[lo]);
}

double mean(const std::vector<double>& v) {
    if (v.empty()) return kNaN;
    double total = 0.0;
    for (double x : v) total += x;
    return total / static_cast<double>(v.size());
}

double median(const std::vector<double>& v) { return quantile7(v, 0.5); }

std::vector<double> finite(const std::vector<double>& v) {
    std::vector<double> out;
    out.reserve(v.size());
    for (double x : v)
        if (std::isfinite(x)) out.push_back(x);
    return out;
}

double phi(double x) { return 0.5 * pymath::erfc(-x / pymath::sqrt(2.0)); }

double phiInv(double p) {
    double lo = -40.0, hi = 40.0;
    for (int i = 0; i < 200; ++i) {
        const double mid = (lo + hi) / 2;
        if (phi(mid) < p)
            lo = mid;
        else
            hi = mid;
    }
    return (lo + hi) / 2;
}

double zOf(double level) { return phiInv(1.0 - (1.0 - level) / 2.0); }

double binomCdf(std::int64_t k, std::int64_t n, double p) {
    if (k < 0) return 0.0;
    if (k >= n || p <= 0.0) return 1.0;
    if (p >= 1.0) return 0.0;
    const double lp = pymath::log(p), lq = pymath::log1p(-p);
    std::vector<double> terms;
    terms.reserve(static_cast<std::size_t>(k + 1));
    const double ln = pymath::lgamma(static_cast<double>(n + 1));
    for (std::int64_t i = 0; i <= k; ++i)
        terms.push_back(pymath::exp(ln - pymath::lgamma(static_cast<double>(i + 1)) - pymath::lgamma(static_cast<double>(n - i + 1)) +
                                    static_cast<double>(i) * lp + static_cast<double>(n - i) * lq));
    return pyMin(1.0, pySum(terms));
}

std::string equivalenceOutcome(bool different, bool equivalent, double margin) {
    if (different && equivalent) return "difference but within margin";
    if (equivalent) return "equivalent within +/-" + pyFormatG(margin);
    return different ? "difference" : "inconclusive";
}

Json effectRow(const std::string& effect, double estimate, double low, double high, const std::string& method, std::int64_t nUnits,
               std::int64_t nClusters, std::int64_t zeros, double level, const Json& extra) {
    Json row = Json::object();
    row["effect"] = effect;
    row["estimate"] = estimate;
    Json iv = Json::array();
    iv.push(low);
    iv.push(high);
    row["interval"] = iv;
    row["level"] = level;
    row["method"] = method;
    row["n_units"] = nUnits;
    row["n_clusters"] = nClusters;
    row["zeros"] = zeros;
    if (extra.isObject())
        for (const auto& [k, v] : extra.asObject()) row[k] = v;
    return row;
}

// ---------------------------------------------------------------- bootstrap engine
BootValues bootValues(const Statistic& stat, int resamples, std::uint64_t seed, const std::vector<double>* units,
                      const std::vector<std::vector<double>>* clusters) {
    RandomStream rng(seed);
    BootValues out;
    std::vector<std::size_t> sizes;
    if (clusters)
        for (const auto& c : *clusters) sizes.push_back(c.size());
    std::vector<double> sample;
    for (int r = 0; r < resamples; ++r) {
        sample.clear();
        if (clusters) {
            for (const auto& [c, u] : drawClusterUnits(rng, sizes)) sample.push_back((*clusters)[c][u]);
        } else if (!units->empty()) {
            for (std::size_t i : drawIndices(rng, units->size(), 0)) sample.push_back((*units)[i]);
        }
        const double v = stat(sample);
        if (std::isnan(v))
            ++out.undefined;
        else
            out.values.push_back(v);
    }
    return out;
}

std::pair<double, double> limits(const std::vector<double>& vals, double level) {
    if (vals.empty()) return {kNaN, kNaN};
    const double tail = (1.0 - level) / 2.0;
    return {quantile7(vals, tail), quantile7(vals, 1.0 - tail)};
}

Json percentileBootstrapCi(const std::vector<double>& units, const Statistic& stat, int resamples, std::uint64_t seed, double level,
                           const std::string& effect, std::int64_t zeros) {
    if (units.empty()) {
        Json extra = Json::object();
        extra["reason"] = "no units";
        return effectRow(effect, kNaN, kNaN, kNaN, "percentile_bootstrap_ci", 0, 0, zeros, level, extra);
    }
    const BootValues b = bootValues(stat, resamples, seed, &units, nullptr);
    const auto [lo, hi] = limits(b.values, level);
    Json extra = Json::object();
    extra["resamples"] = resamples;
    extra["seed"] = seed;
    extra["undefined"] = b.undefined;
    const auto n = static_cast<std::int64_t>(units.size());
    return effectRow(effect, stat(units), lo, hi, "percentile_bootstrap_ci", n, n, zeros, level, extra);
}

Json clusterBootstrapCi(const std::vector<std::vector<double>>& clusters, const Statistic& stat, int resamples, std::uint64_t seed,
                        double level, const std::string& effect, std::int64_t zeros) {
    std::vector<std::vector<double>> cl;
    std::vector<double> units;
    for (const auto& c : clusters)
        if (!c.empty()) {
            cl.push_back(c);
            units.insert(units.end(), c.begin(), c.end());
        }
    if (units.empty()) {
        Json extra = Json::object();
        extra["reason"] = "no units";
        return effectRow(effect, kNaN, kNaN, kNaN, "cluster_bootstrap_ci", 0, 0, zeros, level, extra);
    }
    const BootValues b = bootValues(stat, resamples, seed, nullptr, &cl);
    const auto [lo, hi] = limits(b.values, level);
    Json extra = Json::object();
    extra["resamples"] = resamples;
    extra["seed"] = seed;
    extra["undefined"] = b.undefined;
    return effectRow(effect, stat(units), lo, hi, "cluster_bootstrap_ci", static_cast<std::int64_t>(units.size()),
                     static_cast<std::int64_t>(cl.size()), zeros, level, extra);
}

// ---------------------------------------------------------------- Wilcoxon signed-rank
SignedRanks signedRanks(const std::vector<double>& diffs, const std::string& zeroMethod) {
    if (zeroMethod != "wilcox" && zeroMethod != "pratt") throw std::invalid_argument("zero_method '" + zeroMethod + "'");
    const std::vector<double> fin = finite(diffs);
    SignedRanks r;
    r.pairs = static_cast<std::int64_t>(fin.size());
    if (zeroMethod == "pratt") {
        r.pratt = true;
        const std::size_t nAll = fin.size();
        const auto order = orderByAbs(fin);
        std::vector<std::int64_t> full(nAll, 0);
        std::size_t i = 0;
        while (i < nAll) {
            std::size_t j = i;
            while (j + 1 < nAll && std::fabs(fin[order[j + 1]]) == std::fabs(fin[order[i]])) ++j;
            for (std::size_t k = i; k <= j; ++k) full[order[k]] = static_cast<std::int64_t>((i + 1) + (j + 1));
            i = j + 1;
        }
        std::int64_t plus = 0, minus = 0;
        for (std::size_t k = 0; k < nAll; ++k) {
            if (fin[k] == 0) continue;
            r.doubled.push_back(full[k]);
            (fin[k] > 0 ? plus : minus) += full[k];
        }
        r.wPlus = static_cast<double>(plus) / 2.0;
        r.wMinus = static_cast<double>(minus) / 2.0;
        std::vector<std::int64_t> uniq = r.doubled;
        std::sort(uniq.begin(), uniq.end());
        r.ties = std::unique(uniq.begin(), uniq.end()) != uniq.end();
        r.zeros = static_cast<std::int64_t>(nAll - r.doubled.size());
        return r;
    }
    std::vector<double> nonZero;
    for (double d : fin)
        if (d != 0) nonZero.push_back(d);
    const std::size_t n = nonZero.size();
    const auto order = orderByAbs(nonZero);
    r.doubled.assign(n, 0);
    std::size_t i = 0;
    while (i < n) {
        std::size_t j = i;
        while (j + 1 < n && std::fabs(nonZero[order[j + 1]]) == std::fabs(nonZero[order[i]])) ++j;
        if (j > i) {
            const auto t = static_cast<double>(j - i + 1);
            r.ties = true;
            r.tieCorrection += t * t * t - t;
        }
        for (std::size_t k = i; k <= j; ++k) r.doubled[order[k]] = static_cast<std::int64_t>((i + 1) + (j + 1));
        i = j + 1;
    }
    for (std::size_t k = 0; k < n; ++k) {
        if (nonZero[k] > 0)
            r.wPlus += static_cast<double>(r.doubled[k]) / 2.0;
        else
            r.wMinus += static_cast<double>(r.doubled[k]) / 2.0;
    }
    r.zeros = static_cast<std::int64_t>(fin.size() - n);
    return r;
}

Json wilcoxonSignedRank(const std::vector<double>& diffs, const std::string& zeroMethod) {
    const SignedRanks r = signedRanks(diffs, zeroMethod);
    const auto n = static_cast<std::int64_t>(r.doubled.size());
    Json out = Json::object();
    out["pairs"] = r.pairs;
    out["zeros"] = r.zeros;
    out["n"] = n;
    out["w_plus"] = r.wPlus;
    out["w_minus"] = r.wMinus;
    out["p_two_sided"] = 1.0;
    out["p_greater"] = 1.0;
    out["p_less"] = 1.0;
    out["exact"] = true;
    out["ties"] = r.ties;
    out["min_attainable_p"] = 1.0;
    if (n == 0) return out;
    if (n <= kExactLimit) {
        std::int64_t total = 0;
        for (auto d : r.doubled) total += d;
        std::vector<double> dist(static_cast<std::size_t>(total + 1), 0.0), nxt;
        dist[0] = 1.0;
        std::int64_t reach = 0;
        for (auto a : r.doubled) {
            nxt.assign(static_cast<std::size_t>(total + 1), 0.0);
            for (std::int64_t v = 0; v <= reach; ++v) {
                const double dv = dist[static_cast<std::size_t>(v)];
                if (dv != 0.0) {
                    nxt[static_cast<std::size_t>(v)] += 0.5 * dv;
                    nxt[static_cast<std::size_t>(v + a)] += 0.5 * dv;
                }
            }
            reach += a;
            dist.swap(nxt);
        }
        const auto w = static_cast<std::int64_t>(std::nearbyint(2.0 * r.wPlus));
        double le = 0.0, ge = 0.0;
        for (std::int64_t v = 0; v <= total; ++v) {
            if (v <= w) le += dist[static_cast<std::size_t>(v)];
            if (v >= w) ge += dist[static_cast<std::size_t>(v)];
        }
        out["p_two_sided"] = pyMin(1.0, 2.0 * pyMin(le, ge));
        out["p_greater"] = pyMin(1.0, ge);
        out["p_less"] = pyMin(1.0, le);
        out["min_attainable_p"] = pyMin(1.0, 2.0 * std::ldexp(1.0, -static_cast<int>(n)));
        return out;
    }
    const auto nn = static_cast<double>(n);
    double mu = nn * (nn + 1) / 4.0;
    // stats.py evaluates the tie term before the Pratt branch, and Pratt ranks carry tie_correction None, so stats.py
    // raises TypeError for a Pratt test above EXACT_LIMIT; the port reports the same failure.
    if (r.pratt) throw std::runtime_error("unsupported operand type(s) for /: 'NoneType' and 'float' (stats.py: pratt above EXACT_LIMIT)");
    double var = nn * (nn + 1) * (2 * nn + 1) / 24.0 - r.tieCorrection / 48.0;
    const double dev = r.wPlus - mu;
    const double cc = dev > 0 ? 0.5 : (dev < 0 ? -0.5 : 0.0);
    const double sd = var > 0 ? pymath::sqrt(var) : 0.0;
    const bool haveSd = var > 0 && sd != 0.0;
    const double z = haveSd ? (dev - cc) / sd : 0.0;
    const double zg = haveSd ? (dev - 0.5) / sd : 0.0;
    const double zl = haveSd ? (dev + 0.5) / sd : 0.0;
    const double r2 = pymath::sqrt(2.0);
    out["exact"] = false;
    out["p_two_sided"] = pyMin(1.0, pymath::erfc(std::fabs(z) / r2));
    out["p_greater"] = pyMin(1.0, 0.5 * pymath::erfc(zg / r2));
    out["p_less"] = pyMin(1.0, 0.5 * pymath::erfc(-zl / r2));
    out["min_attainable_p"] = 0.0;
    return out;
}

double rankBiserial(const SignedRanks& r) {
    const double t = r.wPlus + r.wMinus;
    return t > 0 ? (r.wPlus - r.wMinus) / t : 0.0;
}

// ---------------------------------------------------------------- sign and permutation tests
Json signTest(const std::vector<double>& diffs, const std::string& zeroMethod) {
    const std::vector<double> d = finite(diffs);
    std::int64_t pos = 0, neg = 0;
    for (double x : d) {
        if (x > 0) ++pos;
        if (x < 0) ++neg;
    }
    const std::int64_t zeros = static_cast<std::int64_t>(d.size()) - pos - neg;
    if (zeroMethod == "pratt") {
        pos += zeros / 2;
        neg += zeros / 2;
        if (zeros % 2) {
            if (pos < neg)
                ++pos;
            else
                ++neg;
        }
    } else if (zeroMethod != "drop") {
        throw std::invalid_argument("zero_method '" + zeroMethod + "'");
    }
    const std::int64_t n = pos + neg;
    Json out = Json::object();
    out["n"] = n;
    out["positive"] = pos;
    out["negative"] = neg;
    out["zeros"] = zeros;
    out["p_two_sided"] = 1.0;
    out["p_greater"] = 1.0;
    out["p_less"] = 1.0;
    if (n) {
        const double le = binomCdf(pos, n, 0.5), ge = 1.0 - binomCdf(pos - 1, n, 0.5);
        out["p_two_sided"] = pyMin(1.0, 2.0 * pyMin(le, ge));
        out["p_greater"] = pyMin(1.0, ge);
        out["p_less"] = pyMin(1.0, le);
    }
    return out;
}

Json permutationTest(const std::vector<double>& diffs, std::uint64_t seed, int flips) {
    const std::vector<double> d = finite(diffs);
    Json out = Json::object();
    out["n"] = static_cast<std::int64_t>(d.size());
    out["mean"] = d.empty() ? kNaN : mean(d);
    out["p_two_sided"] = 1.0;
    out["exact"] = true;
    std::vector<double> nz;
    for (double x : d)
        if (x != 0) nz.push_back(std::fabs(x));
    if (nz.empty()) return out;
    const double target = std::fabs(pySum(d)), tol = 1e-9 * (1.0 + pySum(nz));
    std::vector<double> s(nz.size());
    if (static_cast<int>(nz.size()) <= kPermutationExactMax) {
        std::int64_t hits = 0;
        const std::int64_t total = std::int64_t{1} << nz.size();
        for (std::int64_t mask = 0; mask < total; ++mask) {
            for (std::size_t i = 0; i < nz.size(); ++i) s[i] = ((mask >> i) & 1) ? -nz[i] : nz[i];
            hits += std::fabs(pySum(s)) >= target - tol;
        }
        out["p_two_sided"] = static_cast<double>(hits) / static_cast<double>(total);
        return out;
    }
    PyRandom rng(seed);
    std::int64_t hits = 0;
    for (int f = 0; f < flips; ++f) {
        const std::vector<bool> flipped = drawFlips(rng, nz.size());
        for (std::size_t i = 0; i < nz.size(); ++i) s[i] = flipped[i] ? -nz[i] : nz[i];
        hits += std::fabs(pySum(s)) >= target - tol;
    }
    out["p_two_sided"] = static_cast<double>(1 + hits) / static_cast<double>(flips + 1);
    out["exact"] = false;
    out["flips"] = flips;
    out["seed"] = seed;
    return out;
}

// ---------------------------------------------------------------- Hodges-Lehmann
double walshMedian(const std::vector<double>& d) {
    if (d.empty()) return kNaN;
    std::vector<double> w;
    w.reserve(d.size() * (d.size() + 1) / 2);
    for (std::size_t i = 0; i < d.size(); ++i)
        for (std::size_t j = i; j < d.size(); ++j) w.push_back((d[i] + d[j]) / 2.0);
    return median(w);
}

namespace {
std::int64_t zeroCount(const std::vector<double>& d) {
    return static_cast<std::int64_t>(std::count(d.begin(), d.end(), 0.0));
}
}  // namespace

Json hodgesLehmann(const std::vector<double>& diffs, int resamples, std::uint64_t seed, double level) {
    const std::vector<double> d = finite(diffs);
    Json row = percentileBootstrapCi(d, walshMedian, resamples, seed, level, "hodges_lehmann_shift");
    row["zeros"] = zeroCount(d);
    return row;
}

Json hodgesLehmannClustered(const std::vector<std::vector<double>>& clusters, int resamples, std::uint64_t seed, double level) {
    std::vector<std::vector<double>> cl;
    std::vector<double> d;
    for (const auto& c : clusters) {
        cl.push_back(finite(c));
        d.insert(d.end(), cl.back().begin(), cl.back().end());
    }
    Json row = clusterBootstrapCi(cl, walshMedian, resamples, seed, level, "hodges_lehmann_shift");
    row["zeros"] = zeroCount(d);
    return row;
}

std::pair<std::pair<double, double>, std::int64_t> hlExactInterval(const std::vector<double>& diffs, double level) {
    const std::vector<double> d = finite(diffs);
    const std::size_t n = d.size();
    std::vector<double> walsh;
    walsh.reserve(n * (n + 1) / 2);
    for (std::size_t i = 0; i < n; ++i)
        for (std::size_t j = i; j < n; ++j) walsh.push_back((d[i] + d[j]) / 2.0);
    std::stable_sort(walsh.begin(), walsh.end());
    const std::size_t m = walsh.size();
    std::vector<double> dist(m + 1, 0.0), nxt(m + 1, 0.0);
    dist[0] = 1.0;
    for (std::size_t r = 1; r <= n; ++r) {
        for (std::size_t t = 0; t <= m; ++t) nxt[t] = dist[t] * 0.5 + (t >= r ? dist[t - r] * 0.5 : 0.0);
        dist.swap(nxt);
    }
    const double half = (1.0 - level) / 2.0;
    double cum = 0.0;
    std::size_t c = 0;
    for (std::size_t k = 0; k <= m; ++k) {
        cum += dist[k];
        if (cum > half + 1e-12) break;
        c = k + 1;
    }
    if (c == 0) return {{-std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity()}, 0};
    return {{walsh[c - 1], walsh[m - c]}, static_cast<std::int64_t>(c)};
}

// ---------------------------------------------------------------- paired TOST
Json tostPaired(const std::vector<double>& diffs, double margin, bool marginIsInt) {
    if (!(std::isfinite(margin) && margin > 0)) throw std::invalid_argument("margin must be a positive number, got " + pyRepr(margin));
    const std::vector<double> d = finite(diffs);
    std::vector<double> plus(d), minus(d);
    for (auto& x : plus) x = x + margin;
    for (auto& x : minus) x = x - margin;
    const double pLower = wilcoxonSignedRank(plus)["p_greater"].asDouble();
    const double pUpper = wilcoxonSignedRank(minus)["p_less"].asDouble();
    const double pTost = pyMax(pLower, pUpper);
    const double pDiff = wilcoxonSignedRank(d)["p_two_sided"].asDouble();
    const auto [iv90, c90] = hlExactInterval(d, 0.90);
    const auto [iv95, c95] = hlExactInterval(d, 0.95);
    (void)c95;
    const double est = d.empty() ? kNaN : walshMedian(d);
    const bool inside = std::isfinite(iv90.first) && std::isfinite(iv90.second) && -margin < iv90.first && iv90.second < margin;
    const bool different = pDiff < kAlphaTost, equivalent = pTost < kAlphaTost && inside;
    Json row = Json::object();
    row["kind"] = "paired_location";
    row["margin"] = marginIsInt ? Json(static_cast<std::int64_t>(margin)) : Json(margin);
    row["estimate"] = est;
    Json a = Json::array(), b = Json::array();
    a.push(iv90.first);
    a.push(iv90.second);
    b.push(iv95.first);
    b.push(iv95.second);
    row["interval90"] = a;
    row["interval95"] = b;
    row["p_lower"] = pLower;
    row["p_upper"] = pUpper;
    row["p_tost"] = pTost;
    row["p_difference"] = pDiff;
    row["equivalent"] = equivalent;
    row["different"] = different;
    row["outcome"] = equivalenceOutcome(different, equivalent, margin);
    row["method"] = "wilcoxon_tost_hl_exact";
    row["n"] = static_cast<std::int64_t>(d.size());
    row["hl_order"] = c90;
    return row;
}

// ---------------------------------------------------------------- power and MDE
namespace {

// `_wilcoxon_critical`: smallest W+ whose package p_greater is <= alpha for n untied pairs; -1 for None. Pure, so cached.
std::int64_t wilcoxonCritical(std::int64_t n, double alpha) {
    thread_local std::map<std::pair<std::int64_t, double>, std::int64_t> cache;
    const auto key = std::make_pair(n, alpha);
    if (auto it = cache.find(key); it != cache.end()) return it->second;
    auto pAt = [n](std::int64_t w) {
        std::vector<double> v(static_cast<std::size_t>(n));
        std::int64_t left = w;
        std::vector<int> signs(static_cast<std::size_t>(n), -1);
        for (std::int64_t r = n; r >= 1; --r)
            if (r <= left) {
                signs[static_cast<std::size_t>(r - 1)] = 1;
                left -= r;
            }
        for (std::int64_t r = 1; r <= n; ++r) v[static_cast<std::size_t>(r - 1)] = static_cast<double>(signs[static_cast<std::size_t>(r - 1)] * r);
        return wilcoxonSignedRank(v)["p_greater"].asDouble();
    };
    std::int64_t lo = 0, hi = n * (n + 1) / 2, result = -1;
    if (!(pAt(hi) > alpha)) {
        while (lo < hi) {
            const std::int64_t mid = (lo + hi) / 2;
            if (pAt(mid) <= alpha)
                hi = mid;
            else
                lo = mid + 1;
        }
        result = lo;
    }
    cache[key] = result;
    return result;
}

}  // namespace

Json powerWilcoxon(std::int64_t n, double effect, double alpha, int reps, std::uint64_t seed) {
    PyRandom rng(seed);
    const std::int64_t crit = wilcoxonCritical(n, alpha);
    std::int64_t hits = 0;
    std::vector<double> d(static_cast<std::size_t>(n));
    for (int rep = 0; rep < reps; ++rep) {
        for (auto& x : d) x = rng.gauss(effect, 1.0);
        if (crit < 0) continue;
        const SignedRanks r = signedRanks(d);
        if (r.ties || r.zeros)
            hits += wilcoxonSignedRank(d)["p_greater"].asDouble() <= alpha;
        else
            hits += r.wPlus >= static_cast<double>(crit);
    }
    const double p = static_cast<double>(hits) / static_cast<double>(reps);
    Json out = Json::object();
    out["power"] = p;
    out["mc_se"] = pymath::sqrt(p * (1 - p) / static_cast<double>(reps));
    out["reps"] = reps;
    out["test"] = "wilcoxon_signed_rank";
    out["n"] = n;
    out["effect"] = effect;
    out["prob_positive"] = phi(effect);
    out["alpha"] = alpha;
    out["seed"] = seed;
    return out;
}

double mde(const std::function<double(double)>& powerOfEffect, double target, double lo, double hi, double tol) {
    if (powerOfEffect(hi) < target) return kNaN;
    while (hi - lo > tol) {
        const double mid = (lo + hi) / 2;
        if (powerOfEffect(mid) >= target)
            hi = mid;
        else
            lo = mid;
    }
    return hi;
}

}  // namespace mg::xstats
