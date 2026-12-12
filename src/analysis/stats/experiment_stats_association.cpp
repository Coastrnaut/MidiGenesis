// MG-901: the association part of scripts/experiments/stats.py, statement by statement (specs/901-*/research.md):
// _ranks, spearman, kendall_tau_b, pearson_r, spearman_row / kendall_row, _icc1_parts / icc1, auc_mann_whitney,
// cliffs_delta, known_groups, cohen_kappa, _betacf / _betai / t_sf, cluster_mean_t, correlation_matrix,
// jacobi_eigenvalues, average_linkage, clusters_at, effective_number, effective_number_ci, song_means and mtmm.
// Bootstraps draw indices with the MG-898 routines so the RandomStream sequence equals `_draw` / `_resample`.
#include <algorithm>
#include <cmath>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/core/python_math.h"

namespace mg::xstats {

namespace {

double pyMin(double a, double b) { return b < a ? b : a; }
double sq(double x) { return pymath::pow(x, 2.0); }  // CPython float ** 2
std::size_t distinct(std::vector<double> v) {           // len(set(v)) for finite floats (-0.0 == 0.0)
    std::sort(v.begin(), v.end());
    std::size_t n = 0;
    for (std::size_t i = 0; i < v.size(); ++i)
        if (i == 0 || v[i] != v[i - 1]) ++n;
    return n;
}

Json strings(const std::vector<std::string>& v) {
    Json a = Json::array();
    for (const auto& s : v) a.push(s);
    return a;
}

Json bootRow(const std::string& effect, double estimate, const BootValues& b, const char* method, std::int64_t nUnits,
             std::int64_t nClusters, double level, int resamples, std::uint64_t seed, Json extra = Json::object()) {
    const auto [lo, hi] = limits(b.values, level);
    extra["resamples"] = resamples;
    extra["seed"] = seed;
    extra["undefined"] = b.undefined;
    return effectRow(effect, estimate, lo, hi, method, nUnits, nClusters, 0, level, extra);
}

Json noUnitsRow(const std::string& effect, const char* method, double level) {
    Json extra = Json::object();
    extra["reason"] = "no units";
    return effectRow(effect, kNaN, kNaN, kNaN, method, 0, 0, 0, level, extra);
}

}  // namespace

// ---------------------------------------------------------------- index bootstrap
BootValues bootIndexed(const IndexStatistic& stat, int resamples, std::uint64_t seed, std::size_t units) {
    RandomStream rng(seed);
    BootValues out;
    for (int r = 0; r < resamples; ++r) {
        const double v = stat(drawIndices(rng, units, 0));
        if (std::isnan(v))
            ++out.undefined;
        else
            out.values.push_back(v);
    }
    return out;
}

BootValues bootClusterIndexed(const ClusterIndexStatistic& stat, int resamples, std::uint64_t seed,
                              const std::vector<std::size_t>& clusterSizes) {
    RandomStream rng(seed);
    BootValues out;
    for (int r = 0; r < resamples; ++r) {
        const double v = stat(drawClusterUnits(rng, clusterSizes));
        if (std::isnan(v))
            ++out.undefined;
        else
            out.values.push_back(v);
    }
    return out;
}

// ---------------------------------------------------------------- correlations
std::vector<double> ranks(const std::vector<double>& xs) {
    std::vector<std::size_t> order(xs.size());
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return xs[a] < xs[b]; });
    std::vector<double> r(xs.size(), 0.0);
    std::size_t i = 0;
    while (i < xs.size()) {
        std::size_t j = i;
        while (j + 1 < xs.size() && xs[order[j + 1]] == xs[order[i]]) ++j;
        for (std::size_t k = i; k <= j; ++k) r[order[k]] = static_cast<double>(i + j) / 2 + 1;
        i = j + 1;
    }
    return r;
}

namespace {
double pearsonOf(const std::vector<double>& x, const std::vector<double>& y) {
    const double mx = pySum(x) / static_cast<double>(x.size()), my = pySum(y) / static_cast<double>(y.size());
    std::vector<double> num, sx, sy;
    for (std::size_t i = 0; i < x.size() && i < y.size(); ++i) num.push_back((x[i] - mx) * (y[i] - my));
    for (double a : x) sx.push_back(sq(a - mx));
    for (double b : y) sy.push_back(sq(b - my));
    return pySum(num) / pymath::sqrt(pySum(sx) * pySum(sy));
}
}  // namespace

double spearman(const std::vector<double>& x, const std::vector<double>& y) {
    if (x.size() != y.size() || distinct(x) < 2 || distinct(y) < 2) return kNaN;
    return pearsonOf(ranks(x), ranks(y));
}

double pearsonR(const std::vector<double>& x, const std::vector<double>& y) {
    if (x.size() != y.size() || distinct(x) < 2 || distinct(y) < 2) return kNaN;
    return pearsonOf(x, y);
}

double kendallTauB(const std::vector<double>& x, const std::vector<double>& y) {
    std::int64_t conc = 0, disc = 0, tx = 0, ty = 0;
    const std::size_t n = x.size();
    for (std::size_t i = 0; i < n; ++i)
        for (std::size_t j = i + 1; j < n; ++j) {
            const double dx = x[i] - x[j], dy = y[i] - y[j];
            if (dx == 0 && dy == 0) continue;
            if (dx == 0)
                ++tx;
            else if (dy == 0)
                ++ty;
            else if (dx * dy > 0)
                ++conc;
            else
                ++disc;
        }
    const double den = pymath::sqrt(static_cast<double>((conc + disc + tx) * (conc + disc + ty)));
    return den != 0.0 ? static_cast<double>(conc - disc) / den : kNaN;
}

Json correlationRow(bool kendall, const std::vector<double>& x, const std::vector<double>& y,
                    const std::vector<std::vector<std::pair<double, double>>>* clusters, int resamples, std::uint64_t seed,
                    double level) {
    const std::string name = kendall ? "kendall_tau_b" : "spearman_rho";
    auto corr = [kendall](const std::vector<double>& a, const std::vector<double>& b) { return kendall ? kendallTauB(a, b) : spearman(a, b); };
    if (clusters) {
        std::vector<std::vector<std::pair<double, double>>> cl;
        std::vector<double> ux, uy;
        std::vector<std::size_t> sizes;
        for (const auto& c : *clusters)
            if (!c.empty()) {
                cl.push_back(c);
                sizes.push_back(c.size());
                for (const auto& [a, b] : c) {
                    ux.push_back(a);
                    uy.push_back(b);
                }
            }
        if (ux.empty()) return noUnitsRow(name, "cluster_bootstrap_ci", level);
        const BootValues b = bootClusterIndexed(
            [&](const std::vector<std::pair<std::size_t, std::size_t>>& idx) {
                std::vector<double> a, c;
                for (const auto& [ci, ui] : idx) {
                    a.push_back(cl[ci][ui].first);
                    c.push_back(cl[ci][ui].second);
                }
                return corr(a, c);
            },
            resamples, seed, sizes);
        return bootRow(name, corr(ux, uy), b, "cluster_bootstrap_ci", static_cast<std::int64_t>(ux.size()),
                       static_cast<std::int64_t>(cl.size()), level, resamples, seed);
    }
    const std::size_t n = std::min(x.size(), y.size());  // list(zip(x, y))
    if (n == 0) return noUnitsRow(name, "percentile_bootstrap_ci", level);
    const std::vector<double> ux(x.begin(), x.begin() + static_cast<std::ptrdiff_t>(n)), uy(y.begin(), y.begin() + static_cast<std::ptrdiff_t>(n));
    const BootValues b = bootIndexed(
        [&](const std::vector<std::size_t>& idx) {
            std::vector<double> a, c;
            for (std::size_t i : idx) {
                a.push_back(ux[i]);
                c.push_back(uy[i]);
            }
            return corr(a, c);
        },
        resamples, seed, n);
    const auto nn = static_cast<std::int64_t>(n);
    return bootRow(name, corr(ux, uy), b, "percentile_bootstrap_ci", nn, nn, level, resamples, seed);
}

// ---------------------------------------------------------------- ICC(1)
namespace {
struct IccParts {
    bool ok = false;
    double icc = kNaN, between = kNaN, within = kNaN, n0 = kNaN;
};
IccParts icc1Parts(const std::vector<const std::vector<double>*>& groups) {
    IccParts p;
    const auto k = static_cast<std::int64_t>(groups.size());
    std::int64_t n = 0, sumSq = 0;
    for (const auto* g : groups) {
        n += static_cast<std::int64_t>(g->size());
        sumSq += static_cast<std::int64_t>(g->size() * g->size());
    }
    if (k < 2 || n <= k) return p;
    std::vector<double> all;
    for (const auto* g : groups) all.insert(all.end(), g->begin(), g->end());
    const double grand = pySum(all) / static_cast<double>(n);
    std::vector<double> means;
    for (const auto* g : groups) means.push_back(pySum(*g) / static_cast<double>(g->size()));
    std::vector<double> b, w;
    for (std::size_t i = 0; i < groups.size(); ++i) {
        b.push_back(static_cast<double>(groups[i]->size()) * sq(means[i] - grand));
        for (double x : *groups[i]) w.push_back(sq(x - means[i]));
    }
    const double msb = pySum(b) / static_cast<double>(k - 1);
    const double msw = pySum(w) / static_cast<double>(n - k);
    const double n0 = (static_cast<double>(n) - static_cast<double>(sumSq) / static_cast<double>(n)) / static_cast<double>(k - 1);
    const double den = msb + (n0 - 1.0) * msw;
    p.ok = true;
    p.icc = den > 0 ? (msb - msw) / den : kNaN;
    p.between = (msb - msw) / n0;
    p.within = msw;
    p.n0 = n0;
    return p;
}
}  // namespace

Json icc1(const std::vector<std::vector<double>>& groups, int resamples, std::uint64_t seed, double level) {
    std::vector<std::vector<double>> gs;
    for (const auto& g : groups) {
        auto f = finite(g);
        if (!f.empty()) gs.push_back(std::move(f));
    }
    std::int64_t n = 0;
    std::vector<const std::vector<double>*> ptrs;
    for (const auto& g : gs) {
        n += static_cast<std::int64_t>(g.size());
        ptrs.push_back(&g);
    }
    const char* method = "cluster_bootstrap_ci (clusters resampled whole)";
    const auto nc = static_cast<std::int64_t>(gs.size());
    const IccParts parts = icc1Parts(ptrs);
    if (!parts.ok) {
        Json extra = Json::object();
        extra["reason"] = "fewer than 2 clusters or no replicate within a cluster";
        return effectRow("icc1", kNaN, kNaN, kNaN, method, n, nc, 0, level, extra);
    }
    const BootValues b = bootIndexed(
        [&](const std::vector<std::size_t>& idx) {
            std::vector<const std::vector<double>*> sample;
            for (std::size_t i : idx) sample.push_back(&gs[i]);
            const IccParts q = icc1Parts(sample);
            return q.ok ? q.icc : kNaN;
        },
        resamples, seed, gs.size());
    Json extra = Json::object();
    Json comp = Json::object();
    comp["between"] = parts.between;
    comp["within"] = parts.within;
    extra["components"] = comp;
    extra["n0"] = parts.n0;
    return bootRow("icc1", parts.icc, b, method, n, nc, level, resamples, seed, extra);
}

// ---------------------------------------------------------------- AUC, Cliff's delta, known groups
double aucMannWhitney(const std::vector<double>& high, const std::vector<double>& low) {
    const auto h = finite(high), lo = finite(low);
    if (h.empty() || lo.empty()) return kNaN;
    std::vector<double> wins;
    wins.reserve(h.size() * lo.size());
    for (double a : h)
        for (double b : lo) wins.push_back((a > b ? 1.0 : 0.0) + 0.5 * (a == b ? 1.0 : 0.0));
    return pySum(wins) / static_cast<double>(h.size() * lo.size());
}

double cliffsDelta(const std::vector<double>& high, const std::vector<double>& low) { return 2.0 * aucMannWhitney(high, low) - 1.0; }

Json knownGroups(const std::vector<std::pair<std::vector<double>, std::vector<double>>>& songs, int resamples, std::uint64_t seed,
                 double level) {
    // clusters of (is_high, value) units, songs without values dropped
    std::vector<std::vector<std::pair<bool, double>>> cl;
    for (const auto& [h, lo] : songs) {
        std::vector<std::pair<bool, double>> c;
        for (double v : finite(h)) c.emplace_back(true, v);
        for (double v : finite(lo)) c.emplace_back(false, v);
        if (!c.empty()) cl.push_back(std::move(c));
    }
    std::vector<std::size_t> sizes;
    std::vector<std::pair<bool, double>> units;
    for (const auto& c : cl) {
        sizes.push_back(c.size());
        units.insert(units.end(), c.begin(), c.end());
    }
    auto grouped = [](const std::vector<std::pair<bool, double>>& u, bool delta) {
        std::vector<double> h, lo;
        for (const auto& [isHigh, v] : u) (isHigh ? h : lo).push_back(v);
        return delta ? cliffsDelta(h, lo) : aucMannWhitney(h, lo);
    };
    auto row = [&](bool delta) {
        const std::string effect = delta ? "cliffs_delta" : "auc";
        Json r;
        if (units.empty()) {
            r = noUnitsRow(effect, "cluster_bootstrap_ci", level);
        } else {
            const BootValues b = bootClusterIndexed(
                [&](const std::vector<std::pair<std::size_t, std::size_t>>& idx) {
                    std::vector<std::pair<bool, double>> u;
                    for (const auto& [ci, ui] : idx) u.push_back(cl[ci][ui]);
                    return grouped(u, delta);
                },
                resamples, seed, sizes);
            r = bootRow(effect, grouped(units, delta), b, "cluster_bootstrap_ci", static_cast<std::int64_t>(units.size()),
                        static_cast<std::int64_t>(cl.size()), level, resamples, seed);
        }
        r["method"] = "mann_whitney_auc with cluster_bootstrap_ci (songs)";
        if (cl.size() < 2) {
            Json iv = Json::array();
            iv.push(kNaN);
            iv.push(kNaN);
            r["interval"] = iv;
            r["reason"] = "fewer than 2 songs: interval not estimable";
        }
        return r;
    };
    Json out = Json::object();
    out["auc"] = row(false);
    out["cliffs_delta"] = row(true);
    out["n_songs"] = static_cast<std::int64_t>(cl.size());
    out["n_dropped_songs"] = static_cast<std::int64_t>(songs.size() - cl.size());
    return out;
}

// ---------------------------------------------------------------- Cohen's kappa
namespace {
std::string labelStr(const Json& v) { return v.isString() ? v.asString() : std::to_string(v.asInt()); }
bool sameRating(const Json& a, const Json& b) {
    if (a.isString() != b.isString()) return false;
    return a.isString() ? a.asString() == b.asString() : a.asInt() == b.asInt();
}
}  // namespace

Json cohenKappa(const std::vector<Json>& rater1, const std::vector<Json>& rater2) {
    const std::size_t n = std::min(rater1.size(), rater2.size());
    Json out = Json::object();
    if (n == 0) {
        out["kappa"] = kNaN;
        out["po"] = kNaN;
        out["pe"] = kNaN;
        out["n"] = std::int64_t{0};
        out["reason"] = "no items";
        return out;
    }
    std::int64_t agree = 0;
    for (std::size_t i = 0; i < n; ++i) agree += sameRating(rater1[i], rater2[i]) ? 1 : 0;
    const double nf = static_cast<double>(n);
    const double po = static_cast<double>(agree) / nf;
    // categories: distinct values ordered by str(x) (distinct values have distinct text here)
    std::vector<std::pair<std::string, Json>> cats;
    std::set<std::string> seen;
    for (std::size_t i = 0; i < n; ++i)
        for (const Json* v : {&rater1[i], &rater2[i]})
            if (seen.insert(labelStr(*v)).second) cats.emplace_back(labelStr(*v), *v);
    std::stable_sort(cats.begin(), cats.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    std::vector<double> terms;
    for (const auto& [_, c] : cats) {
        std::int64_t c1 = 0, c2 = 0;
        for (std::size_t i = 0; i < n; ++i) {
            c1 += sameRating(rater1[i], c) ? 1 : 0;
            c2 += sameRating(rater2[i], c) ? 1 : 0;
        }
        terms.push_back((static_cast<double>(c1) / nf) * (static_cast<double>(c2) / nf));
    }
    const double pe = pySum(terms);
    out["po"] = po;
    out["pe"] = pe;
    out["n"] = static_cast<std::int64_t>(n);
    if (pe >= 1.0) {
        out["kappa"] = kNaN;
        out["reason"] = "expected agreement 1 (one category)";
        return out;
    }
    out["kappa"] = (po - pe) / (1 - pe);
    return out;
}

// ---------------------------------------------------------------- Student t and the cluster mean t test
namespace {
double betacf(double a, double b, double x) {
    const double tiny = 1e-300, qab = a + b, qap = a + 1.0, qam = a - 1.0;
    double c = 1.0, d = 1.0 - qab * x / qap;
    d = 1.0 / (std::fabs(d) > tiny ? d : tiny);
    double h = d;
    for (int m = 1; m < 1000; ++m) {
        const int m2 = 2 * m;
        const double md = static_cast<double>(m), m2d = static_cast<double>(m2);
        const double aas[2] = {md * (b - md) * x / ((qam + m2d) * (a + m2d)), -(a + md) * (qab + md) * x / ((a + m2d) * (qap + m2d))};
        for (double aa : aas) {
            d = 1.0 + aa * d;
            d = 1.0 / (std::fabs(d) > tiny ? d : tiny);
            c = 1.0 + aa / c;
            c = std::fabs(c) > tiny ? c : tiny;
            h *= d * c;
        }
        if (std::fabs(d * c - 1.0) < 1e-15) break;
    }
    return h;
}

double betai(double a, double b, double x) {
    if (x <= 0.0) return 0.0;
    if (x >= 1.0) return 1.0;
    const double front = pymath::exp(pymath::lgamma(a + b) - pymath::lgamma(a) - pymath::lgamma(b) + a * pymath::log(x) + b * pymath::log1p(-x));
    if (x < (a + 1.0) / (a + b + 2.0)) return front * betacf(a, b, x) / a;
    return 1.0 - front * betacf(b, a, 1.0 - x) / b;
}
}  // namespace

double tSf(double t, double df) {
    const double tail = 0.5 * betai(df / 2.0, 0.5, df / (df + t * t));
    return t >= 0 ? tail : 1.0 - tail;
}

Json clusterMeanT(const std::vector<std::vector<double>>& clusters, double mu) {
    std::vector<double> means;
    for (const auto& c : clusters) {
        const auto f = finite(c);
        if (!f.empty()) means.push_back(mean(f));
    }
    const auto k = static_cast<std::int64_t>(means.size());
    Json out = Json::object();
    const double m = means.empty() ? kNaN : mean(means);
    out["clusters"] = k;
    out["mean"] = m;
    out["df"] = k - 1;
    out["t"] = kNaN;
    out["p_two_sided"] = kNaN;
    out["p_greater"] = kNaN;
    out["p_less"] = kNaN;
    if (k < 2) {
        out["reason"] = "fewer than 2 clusters";
        return out;
    }
    std::vector<double> dev;
    for (double x : means) dev.push_back(sq(x - m));
    const double sd = pymath::sqrt(pySum(dev) / static_cast<double>(k - 1));
    if (sd == 0.0) {
        out["reason"] = "no variation between cluster means";
        return out;
    }
    const double t = (m - mu) / (sd / pymath::sqrt(static_cast<double>(k)));
    const double df = static_cast<double>(k - 1);
    const double g = tSf(t, df), l = tSf(-t, df);
    out["t"] = t;
    out["sd"] = sd;
    out["p_two_sided"] = pyMin(1.0, 2.0 * pyMin(g, l));
    out["p_greater"] = g;
    out["p_less"] = l;
    return out;
}

// ---------------------------------------------------------------- correlation matrix and its summaries
Json correlationMatrix(const MetricTable& table, double maxUnknown, bool withPearson) {
    std::set<std::string> songSet;
    for (const auto& [m, col] : table)
        for (const auto& [s, v] : col) songSet.insert(s);
    const std::size_t nSongs = songSet.size();
    std::vector<std::pair<std::string, std::map<std::string, double>>> keep;
    Json excluded = Json::array();
    for (const auto& [m, col] : table) {
        std::map<std::string, double> known;
        for (const auto& [s, v] : col)
            if (std::isfinite(v)) known[s] = v;
        const double share = nSongs ? 1.0 - static_cast<double>(known.size()) / static_cast<double>(nSongs) : 1.0;
        std::vector<double> vals;
        for (const auto& [s, v] : known) vals.push_back(v);
        if (share > maxUnknown) {
            Json e = Json::object();
            e["metric"] = m;
            e["reason"] = "unknown on more than 20% of songs";
            e["unknown_share"] = share;
            excluded.push(e);
        } else if (distinct(vals) < 2) {
            Json e = Json::object();
            e["metric"] = m;
            e["reason"] = "constant";
            e["unknown_share"] = share;
            excluded.push(e);
        } else {
            keep.emplace_back(m, std::move(known));
        }
    }
    const std::size_t k = keep.size();
    std::vector<std::vector<double>> rho(k, std::vector<double>(k, kNaN)), pr(k, std::vector<double>(k, kNaN));
    std::vector<std::vector<std::int64_t>> n(k, std::vector<std::int64_t>(k, 0));
    for (std::size_t i = 0; i < k; ++i) {
        rho[i][i] = 1.0;
        pr[i][i] = 1.0;
        n[i][i] = static_cast<std::int64_t>(keep[i].second.size());
    }
    for (std::size_t i = 0; i < k; ++i)
        for (std::size_t j = i + 1; j < k; ++j) {
            std::vector<double> x, y;
            for (const auto& [s, v] : keep[i].second) {
                auto it = keep[j].second.find(s);
                if (it != keep[j].second.end()) {
                    x.push_back(v);
                    y.push_back(it->second);
                }
            }
            rho[i][j] = rho[j][i] = x.size() >= 2 ? spearman(x, y) : kNaN;
            n[i][j] = n[j][i] = static_cast<std::int64_t>(x.size());
            if (withPearson) pr[i][j] = pr[j][i] = x.size() >= 2 ? pearsonR(x, y) : kNaN;
        }
    auto matrix = [](const auto& mtx) {
        Json a = Json::array();
        for (const auto& row : mtx) {
            Json r = Json::array();
            for (const auto v : row) r.push(v);
            a.push(r);
        }
        return a;
    };
    Json out = Json::object();
    std::vector<std::string> names;
    for (const auto& [m, _] : keep) names.push_back(m);
    out["metrics"] = strings(names);
    out["rho"] = matrix(rho);
    out["n"] = matrix(n);
    out["excluded"] = excluded;
    out["n_songs"] = static_cast<std::int64_t>(nSongs);
    if (withPearson) out["pearson"] = matrix(pr);
    return out;
}

std::vector<double> jacobiEigenvalues(const std::vector<std::vector<double>>& matrix, double tol, int maxSweeps) {
    std::vector<std::vector<double>> a = matrix;
    const std::size_t k = a.size();
    std::vector<double> sqs;
    for (const auto& row : a)
        for (double v : row) sqs.push_back(v * v);
    double scale = pymath::sqrt(pySum(sqs));
    if (scale == 0.0) scale = 1.0;
    for (int sweep = 0; sweep < maxSweeps; ++sweep) {
        std::vector<double> off;
        for (std::size_t i = 0; i < k; ++i)
            for (std::size_t j = 0; j < k; ++j)
                if (i != j) off.push_back(sq(a[i][j]));
        if (pymath::sqrt(pySum(off)) <= tol * scale) break;
        for (std::size_t p = 0; p + 1 < k; ++p)
            for (std::size_t q = p + 1; q < k; ++q) {
                if (a[p][q] == 0.0) continue;
                const double theta = (a[q][q] - a[p][p]) / (2.0 * a[p][q]);
                const double t = (theta >= 0 ? 1.0 : -1.0) / (std::fabs(theta) + pymath::sqrt(theta * theta + 1.0));
                const double c = 1.0 / pymath::sqrt(t * t + 1.0);
                const double s = t * c;
                for (std::size_t r = 0; r < k; ++r) {
                    const double arp = a[r][p], arq = a[r][q];
                    a[r][p] = c * arp - s * arq;
                    a[r][q] = s * arp + c * arq;
                }
                for (std::size_t r = 0; r < k; ++r) {
                    const double apr = a[p][r], aqr = a[q][r];
                    a[p][r] = c * apr - s * aqr;
                    a[q][r] = s * apr + c * aqr;
                }
            }
    }
    std::vector<double> eig;
    for (std::size_t i = 0; i < k; ++i) eig.push_back(a[i][i]);
    std::stable_sort(eig.begin(), eig.end(), [](double x, double y) { return x > y; });  // sorted(reverse=True)
    return eig;
}

namespace {
struct Merge {
    std::vector<std::string> a, b;
    double height;
};
std::vector<Merge> linkage(const std::vector<std::string>& names, const std::vector<std::vector<double>>& rho) {
    std::map<std::string, std::size_t> idx;
    for (std::size_t i = 0; i < names.size(); ++i) idx[names[i]] = i;
    auto dist = [&](const std::string& a, const std::string& b) {
        const double r = rho[idx[a]][idx[b]];
        return std::isnan(r) ? 1.0 : 1.0 - std::fabs(r);
    };
    std::vector<std::vector<std::string>> clusters;
    std::vector<std::string> sorted = names;
    std::sort(sorted.begin(), sorted.end());
    for (const auto& m : sorted) clusters.push_back({m});
    std::vector<Merge> merges;
    while (clusters.size() > 1) {
        bool have = false;
        std::tuple<double, std::string, std::string, std::string> bestKey;
        std::size_t bi = 0, bj = 0;
        double bd = 0.0;
        for (std::size_t i = 0; i < clusters.size(); ++i)
            for (std::size_t j = i + 1; j < clusters.size(); ++j) {
                std::vector<double> ds;
                for (const auto& a : clusters[i])
                    for (const auto& b : clusters[j]) ds.push_back(dist(a, b));
                const double d = mean(ds);
                std::vector<std::string> both = clusters[i];
                both.insert(both.end(), clusters[j].begin(), clusters[j].end());
                const std::string first = *std::min_element(both.begin(), both.end());
                auto key = std::make_tuple(d, first, clusters[i][0], clusters[j][0]);
                if (!have || key < bestKey) {
                    have = true;
                    bestKey = key;
                    bi = i;
                    bj = j;
                    bd = d;
                }
            }
        std::vector<std::string> merged = clusters[bi];
        merged.insert(merged.end(), clusters[bj].begin(), clusters[bj].end());
        std::sort(merged.begin(), merged.end());
        merges.push_back({clusters[bi], clusters[bj], bd});
        std::vector<std::vector<std::string>> next;
        for (std::size_t c = 0; c < clusters.size(); ++c)
            if (c != bi && c != bj) next.push_back(clusters[c]);
        next.push_back(merged);
        std::sort(next.begin(), next.end());
        clusters = std::move(next);
    }
    return merges;
}

std::vector<std::vector<std::string>> clusterGroups(const std::vector<std::string>& names, const std::vector<std::vector<double>>& rho,
                                                    double minAbsRho) {
    std::map<std::string, std::vector<std::string>> groups;
    for (const auto& m : names) groups[m] = {m};
    for (const auto& mg : linkage(names, rho)) {
        if (mg.height > 1.0 - minAbsRho + 1e-12) break;
        std::vector<std::string> merged = mg.a;
        merged.insert(merged.end(), mg.b.begin(), mg.b.end());
        std::sort(merged.begin(), merged.end());
        for (const auto& m : merged) groups[m] = merged;
    }
    std::set<std::vector<std::string>> uniq;
    for (const auto& [_, g] : groups) uniq.insert(g);
    return {uniq.begin(), uniq.end()};
}
}  // namespace

Json averageLinkage(const std::vector<std::string>& names, const std::vector<std::vector<double>>& rho) {
    Json out = Json::array();
    for (const auto& mg : linkage(names, rho)) {
        Json m = Json::array();
        m.push(strings(mg.a));
        m.push(strings(mg.b));
        m.push(mg.height);
        out.push(m);
    }
    return out;
}

Json clustersAt(const std::vector<std::string>& names, const std::vector<std::vector<double>>& rho, double minAbsRho) {
    Json out = Json::array();
    for (const auto& g : clusterGroups(names, rho, minAbsRho)) out.push(strings(g));
    return out;
}

Json effectiveNumber(const std::vector<std::string>& names, const std::vector<std::vector<double>>& rho) {
    std::vector<std::vector<double>> filled = rho;
    for (auto& row : filled)
        for (auto& v : row)
            if (std::isnan(v)) v = 0.0;
    const std::vector<double> eig = jacobiEigenvalues(filled);
    std::vector<double> squares;
    for (double v : eig) squares.push_back(v * v);
    const double s2 = pySum(squares);
    std::int64_t kaiser = 0;
    for (double v : eig) kaiser += v > 1.0 + 1e-12 ? 1 : 0;
    Json out = Json::object();
    out["participation_ratio"] = s2 > 0 ? sq(pySum(eig)) / s2 : kNaN;
    out["kaiser"] = kaiser;
    out["clusters_08"] = static_cast<std::int64_t>(clusterGroups(names, rho, kRedundantRho).size());
    Json e = Json::array();
    for (double v : eig) e.push(v);
    out["eigenvalues"] = e;
    return out;
}

namespace {
std::vector<std::vector<double>> rhoOf(const Json& mat) {
    std::vector<std::vector<double>> rho;
    for (const auto& row : mat["rho"].asArray()) {
        std::vector<double> r;
        for (const auto& v : row.asArray()) r.push_back(v.isNumber() ? v.asDouble() : kNaN);
        rho.push_back(r);
    }
    return rho;
}
std::vector<std::string> namesOf(const Json& mat) {
    std::vector<std::string> names;
    for (const auto& m : mat["metrics"].asArray()) names.push_back(m.asString());
    return names;
}
}  // namespace

Json effectiveNumberCi(const MetricTable& table, int resamples, std::uint64_t seed, double level) {
    std::set<std::string> songSet;
    for (const auto& [m, col] : table)
        for (const auto& [s, v] : col) songSet.insert(s);
    const std::vector<std::string> songs(songSet.begin(), songSet.end());
    auto ratio = [&](const std::vector<std::string>& units) {
        MetricTable t;
        for (const auto& [m, col] : table) {
            auto& tc = t[m];
            for (std::size_t k = 0; k < units.size(); ++k) {
                auto it = col.find(units[k]);
                tc[std::to_string(k) + ":" + units[k]] = it == col.end() ? kNaN : it->second;
            }
        }
        const Json mat = correlationMatrix(t);
        if (mat["metrics"].size() == 0) return kNaN;
        const Json e = effectiveNumber(namesOf(mat), rhoOf(mat));
        return e["participation_ratio"].isNumber() ? e["participation_ratio"].asDouble() : kNaN;
    };
    Json row;
    if (songs.empty()) {
        row = noUnitsRow("participation_ratio", "cluster_bootstrap_ci", level);
    } else {
        const std::vector<std::size_t> sizes(songs.size(), 1);
        const BootValues b = bootClusterIndexed(
            [&](const std::vector<std::pair<std::size_t, std::size_t>>& idx) {
                std::vector<std::string> units;
                for (const auto& [ci, ui] : idx) {
                    (void)ui;
                    units.push_back(songs[ci]);
                }
                return ratio(units);
            },
            resamples, seed, sizes);
        const auto n = static_cast<std::int64_t>(songs.size());
        row = bootRow("participation_ratio", ratio(songs), b, "cluster_bootstrap_ci", n, n, level, resamples, seed);
    }
    row["method"] = "cluster_bootstrap_ci (songs)";
    return row;
}

MetricTable songMeans(const Json& records) {
    std::map<std::string, std::map<std::string, std::vector<double>>> acc;
    for (const auto& r : records.asArray()) {
        const Json& song = r["song"];
        const std::string s = song.isString() ? song.asString() : std::to_string(song.asInt());
        auto& cell = acc[r["metric"].asString()][s];
        const Json& v = r["value"];
        if (isPyNumber(v) && std::isfinite(pyNumber(v))) cell.push_back(pyNumber(v));
    }
    MetricTable out;
    for (const auto& [m, col] : acc)
        for (const auto& [s, v] : col) out[m][s] = v.empty() ? kNaN : mean(v);
    return out;
}

Json mtmm(const MetricTable& table, const std::map<std::string, std::string>& traits, const std::map<std::string, std::string>& methods) {
    MetricTable sub;
    for (const auto& [m, col] : table)
        if (traits.count(m) && methods.count(m)) sub[m] = col;
    const Json mat = correlationMatrix(sub);
    const std::vector<std::string> ms = namesOf(mat);
    const auto rho = rhoOf(mat);
    std::map<std::string, std::size_t> ix;
    for (std::size_t i = 0; i < ms.size(); ++i) ix[ms[i]] = i;
    auto r = [&](const std::string& a, const std::string& b) { return rho[ix[a]][ix[b]]; };
    using Pair = std::pair<std::string, std::string>;
    std::vector<Pair> conv, htmm, hthm;
    for (std::size_t i = 0; i < ms.size(); ++i)
        for (std::size_t j = i + 1; j < ms.size(); ++j) {
            const auto& a = ms[i];
            const auto& b = ms[j];
            const bool sameT = traits.at(a) == traits.at(b), sameM = methods.at(a) == methods.at(b);
            if (sameT && !sameM)
                conv.emplace_back(a, b);
            else if (!sameT && sameM)
                htmm.emplace_back(a, b);
            else if (!sameT && !sameM)
                hthm.emplace_back(a, b);
        }
    std::int64_t c1p = 0, c1t = 0, c2p = 0, c2t = 0, c3p = 0, c3t = 0;
    for (const auto& [a, b] : conv) {
        const double v = r(a, b);
        c1p += v > 0 ? 1 : 0;
        ++c1t;
        for (const auto& [x, y] : {Pair{a, b}, Pair{b, a}})
            for (const auto& z : ms) {
                if (traits.at(z) == traits.at(x)) continue;
                if (methods.at(z) == methods.at(y)) {
                    c2p += v > r(x, z) ? 1 : 0;
                    ++c2t;
                } else if (methods.at(z) == methods.at(x)) {
                    c3p += v > r(x, z) ? 1 : 0;
                    ++c3t;
                }
            }
    }
    std::set<std::string> trSet;
    for (const auto& m : ms) trSet.insert(traits.at(m));
    const std::vector<std::string> tr(trSet.begin(), trSet.end());
    std::map<Pair, std::map<Pair, double>> blocks;
    for (const auto& a : ms)
        for (const auto& b : ms)
            if (traits.at(a) < traits.at(b)) {
                const std::string& m1 = methods.at(a);
                const std::string& m2 = methods.at(b);
                const Pair key = m1 < m2 ? Pair{m1, m2} : Pair{m2, m1};
                blocks[key][Pair{traits.at(a), traits.at(b)}] = r(a, b);
            }
    std::vector<Pair> pairs;
    for (std::size_t i = 0; i < tr.size(); ++i)
        for (std::size_t j = i + 1; j < tr.size(); ++j) pairs.emplace_back(tr[i], tr[j]);
    std::vector<std::vector<double>> vecs;
    for (const auto& [_, blk] : blocks) {
        bool all = true;
        for (const auto& p : pairs) all = all && blk.count(p);
        if (!all) continue;
        std::vector<double> v;
        for (const auto& p : pairs) v.push_back(blk.at(p));
        vecs.push_back(v);
    }
    Json c4 = Json::object();
    if (tr.size() < 3 || vecs.size() < 2) {
        c4["not_estimable"] = "needs at least 3 traits and 2 complete blocks";
    } else {
        for (const auto& v : vecs)
            for (double x : v)
                if (std::isnan(x))
                    throw std::runtime_error("mtmm criterion 4 over an undefined block correlation is not reproduced (stats.py ranks nan values)");
        std::vector<double> agree;
        for (std::size_t i = 0; i < vecs.size(); ++i)
            for (std::size_t j = i + 1; j < vecs.size(); ++j) {
                const double s = spearman(vecs[i], vecs[j]);
                if (!std::isnan(s)) agree.push_back(s);
            }
        c4["mean_rho"] = agree.empty() ? kNaN : mean(agree);
        c4["blocks"] = static_cast<std::int64_t>(vecs.size());
    }
    auto avg = [&](const std::vector<Pair>& ps) {
        std::vector<double> vals;
        for (const auto& [a, b] : ps)
            if (!std::isnan(r(a, b))) vals.push_back(r(a, b));
        return vals.empty() ? kNaN : mean(vals);
    };
    auto crit = [](std::int64_t p, std::int64_t t) {
        Json c = Json::object();
        c["passed"] = p;
        c["total"] = t;
        return c;
    };
    Json out = Json::object();
    out["metrics"] = strings(ms);
    out["excluded"] = mat["excluded"];
    out["convergent_mean"] = avg(conv);
    out["htmm_mean"] = avg(htmm);
    out["hthm_mean"] = avg(hthm);
    Json counts = Json::object();
    counts["convergent"] = static_cast<std::int64_t>(conv.size());
    counts["htmm"] = static_cast<std::int64_t>(htmm.size());
    counts["hthm"] = static_cast<std::int64_t>(hthm.size());
    out["counts"] = counts;
    Json criteria = Json::object();
    criteria["c1"] = crit(c1p, c1t);
    criteria["c2"] = crit(c2p, c2t);
    criteria["c3"] = crit(c3p, c3t);
    criteria["c4"] = c4;
    out["criteria"] = criteria;
    return out;
}

}  // namespace mg::xstats
