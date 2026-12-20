// MG-1439 tension ranking toward a drawn curve (see include/midigenesis/analysis/tension_rank.h). Qt-free.
#include "midigenesis/analysis/tension_rank.h"

#include <algorithm>
#include <cmath>
#include <map>

#include "midigenesis/analysis/metric_registry.h"

namespace mg::analysis {

namespace {

double round4(double v) { return std::round(v * 10000.0) / 10000.0; }

Json correlationJson(const Correlation& c) {
    JsonObject o{{"value", c.value ? Json(round4(*c.value)) : Json()}, {"label", Json(kNotAQualityMeasure)}};
    if (!c.value) o["reason"] = Json(c.reason);
    return Json(std::move(o));
}

}  // namespace

Correlation pearson(const std::vector<double>& a, const std::vector<double>& b) {
    Correlation c;
    const std::size_t n = std::min(a.size(), b.size());
    if (n < 3) {
        c.reason = "fewer than 3 bars";
        return c;
    }
    double ma = 0, mb = 0;
    for (std::size_t i = 0; i < n; ++i) { ma += a[i]; mb += b[i]; }
    ma /= double(n);
    mb /= double(n);
    double sab = 0, saa = 0, sbb = 0;
    for (std::size_t i = 0; i < n; ++i) {
        sab += (a[i] - ma) * (b[i] - mb);
        saa += (a[i] - ma) * (a[i] - ma);
        sbb += (b[i] - mb) * (b[i] - mb);
    }
    if (saa <= 1e-12 || sbb <= 1e-12) {
        c.reason = "no variation in tension or density";
        return c;
    }
    c.value = sab / std::sqrt(saa * sbb);
    return c;
}

TensionRanking rankByTensionCurve(const std::vector<double>& curve, const std::vector<std::pair<std::string, const Composition*>>& candidates) {
    TensionRanking out;
    out.curve = curve;
    std::vector<TensionRankRow> ranked, unranked;
    std::vector<double> poolT, poolD;
    for (const auto& [id, song] : candidates) {
        TensionRankRow row;
        row.id = id;
        std::map<int, double> tension;
        for (const auto& w : tonalTensionCurve(*song)) tension[w.bar] = w.tension;
        std::map<int, double> onsets;
        for (const auto& t : song->tracks)
            for (const auto& n : t.notes)
                if (n.duration > 0) onsets[song->timeMap.tickToBar(n.start).bar] += 1.0;
        double sum = 0;
        std::vector<double> ts, ds;
        for (std::size_t b = 0; b < curve.size(); ++b) {
            auto it = tension.find(static_cast<int>(b));
            if (it == tension.end()) {
                row.tension.push_back(std::nullopt);
                ++row.barsUnmeasured;
                continue;
            }
            row.tension.push_back(it->second);
            sum += std::fabs(curve[b] - it->second);
            ++row.barsUsed;
            ts.push_back(it->second);
            auto o = onsets.find(static_cast<int>(b));
            ds.push_back(o == onsets.end() ? 0.0 : o->second);
        }
        row.densityCorrelation = pearson(ts, ds);
        if (row.barsUsed == 0) {
            row.reason = "no bar of the curve has pitched notes";
            unranked.push_back(std::move(row));
            continue;
        }
        row.distance = sum / row.barsUsed;
        poolT.insert(poolT.end(), ts.begin(), ts.end());
        poolD.insert(poolD.end(), ds.begin(), ds.end());
        ranked.push_back(std::move(row));
    }
    std::stable_sort(ranked.begin(), ranked.end(), [](const TensionRankRow& x, const TensionRankRow& y) { return *x.distance < *y.distance; });
    for (std::size_t i = 0; i < ranked.size(); ++i) ranked[i].rank = static_cast<int>(i + 1);
    out.pooledCorrelation = pearson(poolT, poolD);
    if (ranked.empty()) out.pooledCorrelation = Correlation{std::nullopt, "no candidate is ranked"};
    out.rows = std::move(ranked);
    for (auto& r : unranked) out.rows.push_back(std::move(r));
    return out;
}

Json tensionRankJson(const TensionRanking& r) {
    JsonArray curve, rows;
    for (double v : r.curve) curve.emplace_back(Json(round4(v)));
    for (const auto& row : r.rows) {
        JsonArray t;
        for (const auto& v : row.tension) t.emplace_back(v ? Json(round4(*v)) : Json());
        JsonObject o{{"file", Json(row.id)},
                     {"rank", row.rank > 0 ? Json(row.rank) : Json()},
                     {"distance", row.distance ? Json(round4(*row.distance)) : Json()},
                     {"bars_used", Json(row.barsUsed)},
                     {"bars_unmeasured", Json(row.barsUnmeasured)},
                     {"tension", Json(std::move(t))},
                     {"tension_density_correlation", correlationJson(row.densityCorrelation)}};
        if (!row.reason.empty()) o["reason"] = Json(row.reason);
        rows.emplace_back(std::move(o));
    }
    return Json(JsonObject{
        {"schema", Json(kTensionRankSchema)},
        {"curve", Json(std::move(curve))},
        {"candidates", Json(std::move(rows))},
        {"pooled_tension_density_correlation", correlationJson(r.pooledCorrelation)},
        {"note", Json("Ranked by the mean absolute distance between each candidate's per-bar tonal tension (MG-262) and the drawn "
                      "curve, closest first. A distance to a drawn curve, not a judgement of quality; the ranking claims no "
                      "musical improvement.")}});
}

}  // namespace mg::analysis
