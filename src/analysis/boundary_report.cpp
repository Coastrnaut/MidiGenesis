// MG-1422: the boundary report. See midigenesis/analysis/boundary_report.h.
#include "midigenesis/analysis/boundary_report.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/metrics_batch.h"
#include "midigenesis/analysis/seam_metrics.h"

namespace mg::analysis {

std::vector<int> noveltyPeakBars(const std::vector<std::pair<int, double>>& curve, double threshold) {
    const auto equal = [](double a, double b) { return std::abs(a - b) <= kBoundaryPlateauTolerance; };
    std::vector<int> out;
    for (std::size_t k = 0; k < curve.size();) {
        std::size_t end = k;  // the run of equal values k..end
        while (end + 1 < curve.size() && equal(curve[end + 1].second, curve[k].second)) ++end;
        const double n = curve[k].second;
        const bool aboveBefore = k == 0 || n > curve[k - 1].second;
        const bool aboveAfter = end + 1 == curve.size() || n > curve[end + 1].second;
        if (aboveBefore && aboveAfter && n >= threshold) out.push_back(curve[k].first);
        k = end + 1;
    }
    return out;
}

BoundaryReport boundaryReport(const Composition& song) {
    BoundaryReport r;
    r.bars = song.totalBars();
    std::map<int, double> curve;
    for (const auto& [i, n] : formNoveltyCurve(song)) {
        r.curve.push_back({i + 1, n});
        curve[i + 1] = n;
    }
    // The novelty at curve bar b reads bars b-2 .. b+1, so the last curve bar reads one bar after it.
    if (!r.curve.empty()) r.analysedBars = r.curve.back().first + 1;

    std::vector<BoundaryEntry> all;
    std::vector<int> declaredBars;
    for (const auto& b : seamReport(song).boundaries) {
        BoundaryEntry e;
        e.kind = "declared";
        e.bar = b.bar;
        e.sectionBefore = b.sectionBefore;
        e.sectionAfter = b.sectionAfter;
        if (auto it = curve.find(b.bar); it != curve.end()) e.novelty = it->second;
        for (const auto& [id, v] : b.values) e.seamValues.push_back({id, v});
        for (const auto& [id, why] : b.unknown) e.seamUnknown.push_back({id, why});
        e.cadenceSubtype = b.cadenceSubtype;
        declaredBars.push_back(b.bar);
        all.push_back(std::move(e));
    }
    r.declared = static_cast<int>(all.size());

    for (const int bar : noveltyPeakBars(r.curve)) {
        const double n = curve[bar];
        std::optional<int> nearest;
        for (int d : declaredBars) {
            const int dist = std::abs(bar - d);
            if (!nearest || dist < *nearest) nearest = dist;
        }
        if (nearest && *nearest < kBoundaryProposalMinDistance) continue;
        BoundaryEntry e;
        e.kind = "proposed";
        e.bar = bar;
        e.novelty = n;
        e.nearestDeclared = nearest;
        all.push_back(std::move(e));
        ++r.proposed;
    }
    std::stable_sort(all.begin(), all.end(), [](const BoundaryEntry& a, const BoundaryEntry& b) { return a.bar < b.bar; });
    for (std::size_t i = 0; i < all.size(); ++i) all[i].index = static_cast<int>(i + 1);
    r.boundaries = std::move(all);
    return r;
}

Json boundaryReportJson(const BoundaryReport& r) {
    JsonArray list;
    for (const auto& e : r.boundaries) {
        JsonObject o{{"bar", Json(e.bar)},
                     {"index", Json(e.index)},
                     {"kind", Json(e.kind)},
                     {"novelty", e.novelty ? Json(*e.novelty) : Json()}};
        if (e.kind == "declared") {
            JsonObject values, unknown;
            for (const auto& [id, v] : e.seamValues) values[id] = Json(v);
            for (const auto& [id, why] : e.seamUnknown) unknown[id] = Json(why);
            o["section_before"] = Json(e.sectionBefore);
            o["section_after"] = Json(e.sectionAfter);
            o["measures"] = Json(std::move(values));
            o["unknown"] = Json(std::move(unknown));
            o["cadence"] = e.cadenceSubtype.empty() ? Json() : Json(e.cadenceSubtype);
        } else {
            o["nearest_declared"] = e.nearestDeclared ? Json(*e.nearestDeclared) : Json();
        }
        list.push_back(Json(std::move(o)));
    }
    JsonArray curve;
    for (const auto& [bar, n] : r.curve) curve.push_back(Json(JsonObject{{"bar", Json(bar)}, {"novelty", Json(n)}}));
    return Json(JsonObject{{"analysed_bars", Json(r.analysedBars)},
                           {"bars", Json(r.bars)},
                           {"boundaries", Json(std::move(list))},
                           {"curve", Json(std::move(curve))},
                           {"declared", Json(r.declared)},
                           {"min_distance", Json(kBoundaryProposalMinDistance)},
                           {"proposed", Json(r.proposed)},
                           {"schema", Json(kBoundaryReportSchema)},
                           {"statement", Json(kBoundaryReportStatement)},
                           {"threshold", Json(kBoundaryProposalThreshold)}});
}

Result<BoundaryPlayRange> boundaryPlayRange(const Composition& song, const BoundaryReport& r, int k, int around) {
    if (around < 1 || around > kBoundaryAroundMax)
        return Error{"analysis.boundary.around", "--around is a whole number of bars from 1 to " + std::to_string(kBoundaryAroundMax)};
    if (k < 1 || k > static_cast<int>(r.boundaries.size()))
        return Error{"analysis.boundary.select",
                     r.boundaries.empty() ? std::string("the song has no boundary to select")
                                          : "choose a boundary from 1 to " + std::to_string(r.boundaries.size())};
    const BoundaryEntry& e = r.boundaries[std::size_t(k - 1)];
    auto region = transport::planLoopRegion(song, e.bar, e.bar, around, around - 1);
    if (!region.ok()) return Result<BoundaryPlayRange>(region.error());
    BoundaryPlayRange p;
    p.index = k;
    p.bar = e.bar;
    p.around = around;
    p.region = region.value();
    p.clamped = p.region.contextFromBar != e.bar - around || p.region.contextToBar != e.bar + around - 1;
    return p;
}

Json boundaryPlayRangeJson(const BoundaryPlayRange& p) {
    const auto& g = p.region;
    return Json(JsonObject{{"around", Json(p.around)},
                           {"bar", Json(p.bar)},
                           {"clamped", Json(p.clamped)},
                           {"end_seconds", Json(g.contextEndSeconds)},
                           {"end_tick", Json(static_cast<std::int64_t>(g.contextEnd))},
                           {"first_bar", Json(g.contextFromBar)},
                           {"index", Json(p.index)},
                           {"last_bar", Json(g.contextToBar)},
                           {"start_seconds", Json(g.contextStartSeconds)},
                           {"start_tick", Json(static_cast<std::int64_t>(g.contextStart))}});
}

Composition boundaryExcerpt(const Composition& song, const BoundaryPlayRange& p) {
    return cutBars(song, p.region.contextFromBar - 1, p.region.contextToBar - p.region.contextFromBar + 1);
}

}  // namespace mg::analysis
