// MG-902: stats.py `holm`, `bh`, `adjust_families` and `bca_ci`, statement by statement (research.md D1-D3).
// Python min/max argument order, stable sorts by p, left-to-right float arithmetic, CPython sum and float ** through
// pymath. Qt-free, part of mg_core.
#include <algorithm>
#include <cmath>
#include <numeric>
#include <string>
#include <vector>

#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/core/python_math.h"

namespace mg::xstats {

namespace {

double pyMinD(double a, double b) { return b < a ? b : a; }  // Python min(a, b)
double pyMaxD(double a, double b) { return b > a ? b : a; }  // Python max(a, b)

struct Row {
    Json id;
    double p;
    bool run;
    double adjusted;
    bool rejected;
};

std::vector<Row> rowsOf(const std::vector<PCell>& cells) {
    std::vector<Row> out;
    for (const auto& [id, p] : cells)
        out.push_back({id, p ? pyMinD(1.0, pyMaxD(0.0, *p)) : 1.0, p.has_value(), 1.0, false});
    return out;
}

std::vector<std::size_t> orderByP(const std::vector<Row>& rows) {
    std::vector<std::size_t> order(rows.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return rows[a].p < rows[b].p; });
    return order;
}

Json toJson(const std::vector<Row>& rows) {
    Json out = Json::array();
    for (const auto& r : rows) {
        Json o = Json::object();
        o["id"] = r.id;
        o["p"] = r.p;
        o["run"] = r.run;
        o["adjusted_p"] = r.adjusted;
        o["rejected"] = r.rejected;
        out.push(o);
    }
    return out;
}

std::vector<PCell> cellsOf(const std::vector<std::string>& keys, const Json& raw) {
    std::vector<PCell> cells;
    for (const auto& k : keys) {
        const Json& v = raw[k];  // raw.get(k): missing or null means not run
        cells.emplace_back(Json(k), v.isNull() ? std::nullopt : std::optional<double>(pyNumber(v)));
    }
    return cells;
}

double optionalNumber(const Json& fam, const char* key, double def) { return fam.contains(key) ? pyNumber(fam[key]) : def; }

}  // namespace

Json holm(const std::vector<PCell>& cells, double alpha) {
    auto rows = rowsOf(cells);
    const std::size_t m = rows.size();
    double running = 0.0;
    bool stopped = false;
    const auto order = orderByP(rows);
    for (std::size_t step = 0; step < m; ++step) {
        Row& r = rows[order[step]];
        const double k = static_cast<double>(m - step);
        running = pyMaxD(running, pyMinD(1.0, k * r.p));
        r.adjusted = running;
        if (!stopped && r.run && r.p <= alpha / k)
            r.rejected = true;
        else
            stopped = true;
    }
    return toJson(rows);
}

Json bh(const std::vector<PCell>& cells, double q) {
    auto rows = rowsOf(cells);
    const std::size_t m = rows.size();
    const auto order = orderByP(rows);
    double running = 1.0;
    std::size_t cut = 0;
    for (std::size_t rank = m; rank >= 1; --rank) {  // adjusted p = min over j >= rank of m * p(j) / j
        Row& r = rows[order[rank - 1]];
        running = pyMinD(running, static_cast<double>(m) * r.p / static_cast<double>(rank));
        r.adjusted = running;
        if (!cut && r.p <= static_cast<double>(rank) * q / static_cast<double>(m)) cut = rank;
    }
    for (std::size_t rank = 1; rank <= cut; ++rank) rows[order[rank - 1]].rejected = rows[order[rank - 1]].run;
    return toJson(rows);
}

Json adjustFamilies(const Json& registry, const Json& raw) {
    Json out = Json::object();
    for (const auto& [fid, fam] : registry["families"].asObject()) {  // std::map: sorted by code point like Python
        Json rows;
        if (fam["kind"].asString() == "confirmatory") {
            std::vector<std::string> members;
            for (const auto& m : fam["members"].asArray()) members.push_back(m.asString());
            rows = holm(cellsOf(members, raw), optionalNumber(fam, "alpha", 0.05));
        } else {
            const std::string prefix = fam["member_prefix"].asString();
            std::vector<std::string> keys;
            for (const auto& [k, _] : raw.asObject())
                if (k.rfind(prefix, 0) == 0) keys.push_back(k);  // already sorted
            rows = bh(cellsOf(keys, raw), optionalNumber(fam, "q", 0.05));
        }
        Json f = Json::object();
        f["kind"] = fam["kind"];
        f["correction"] = fam["correction"];
        f["rows"] = rows;
        out[fid] = f;
    }
    return out;
}

Json bcaCi(const std::vector<double>& units, const Statistic& stat, int resamples, std::uint64_t seed, double level,
           const std::vector<std::vector<double>>* clusters, const std::string& effect) {
    const std::string method = "bca_ci (sensitivity only)";
    std::vector<std::vector<double>> cl;
    std::vector<double> u;
    std::vector<std::vector<double>> groups;
    if (clusters) {
        for (const auto& c : *clusters)
            if (!c.empty()) {
                cl.push_back(c);
                u.insert(u.end(), c.begin(), c.end());
            }
        groups = cl;
    } else {
        u = units;
        for (double x : u) groups.push_back({x});
    }
    const auto nU = static_cast<std::int64_t>(u.size());
    const auto nG = static_cast<std::int64_t>(groups.size());
    if (groups.size() < 2) {
        Json extra = Json::object();
        extra["reason"] = "fewer than 2 units or clusters";
        return effectRow(effect, u.empty() ? kNaN : stat(u), kNaN, kNaN, method, nU, nG, 0, level, extra);
    }
    const double est = stat(u);
    const BootValues b = clusters ? bootValues(stat, resamples, seed, nullptr, &cl) : bootValues(stat, resamples, seed, &u, nullptr);
    std::int64_t below = 0;
    for (double v : b.values) below += v < est ? 1 : 0;
    const double share = b.values.empty() ? 0.0 : static_cast<double>(below) / static_cast<double>(b.values.size());
    std::vector<double> jack;
    for (std::size_t i = 0; i < groups.size(); ++i) {
        std::vector<double> rest;
        for (std::size_t j = 0; j < groups.size(); ++j)
            if (j != i) rest.insert(rest.end(), groups[j].begin(), groups[j].end());
        jack.push_back(stat(rest));
    }
    const double jm = mean(jack);
    std::vector<double> cubes, squares;
    for (double t : jack) {
        cubes.push_back(pymath::pow(jm - t, 3.0));
        squares.push_back(pymath::pow(jm - t, 2.0));
    }
    const double num = pySum(cubes), den = pySum(squares);
    const double a = den > 0 ? num / (6.0 * pymath::pow(den, 1.5)) : 0.0;
    Json extra = Json::object();
    extra["resamples"] = resamples;
    extra["seed"] = seed;
    extra["undefined"] = b.undefined;
    extra["acceleration"] = a;
    if (b.values.empty() || share <= 0.0 || share >= 1.0) {
        extra["bias"] = kNaN;
        extra["reason"] = "bias correction undefined (every resample on one side of the estimate)";
        return effectRow(effect, est, kNaN, kNaN, method, nU, nG, 0, level, extra);
    }
    const double z0 = phiInv(share);
    const auto adjusted = [&](double q) {
        const double z = phiInv(q);
        return phi(z0 + (z0 + z) / (1.0 - a * (z0 + z)));
    };
    const double tail = (1.0 - level) / 2.0;
    const double lo = quantile7(b.values, adjusted(tail)), hi = quantile7(b.values, adjusted(1.0 - tail));
    extra["bias"] = z0;
    return effectRow(effect, est, lo, hi, method, nU, nG, 0, level, extra);
}

}  // namespace mg::xstats
