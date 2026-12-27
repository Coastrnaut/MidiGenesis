// MG-3041: see include/midigenesis/analysis/role_metrics.h.
#include "midigenesis/analysis/role_metrics.h"

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/registry_report.h"

namespace mg::analysis {

std::vector<ListedMetric> listedMetricValues(const Composition& song) {
    std::vector<ListedMetric> out;
    for (const auto& v : registryReport(song).values) out.push_back({v.id, v.value, v.confidence, v.unknown, v.explanation});
    for (const auto& b : computeMetricsLegacyV1(song))  // MG-3527: the baseline entries as v1 read them
        for (auto& m : out)
            if (m.id == b.id) m = {b.id, b.value, b.confidence, b.unknown, b.explanation};
    return out;
}

Json listedMetricEntry(const ListedMetric& m) {
    Json e = Json::object();
    e["value"] = m.value;
    e["unknown"] = m.unknown;
    e["confidence"] = m.confidence;
    e["explanation"] = m.explanation;
    return e;
}

std::vector<RoleSong> roleOnlySongs(const Composition& song) {
    std::vector<RoleSong> out;
    for (int role = 0; role <= static_cast<int>(TrackRole::Other); ++role) {
        RoleSong r;
        r.role = roleName(static_cast<TrackRole>(role));
        r.song = song;
        r.song.tracks.clear();
        for (const auto& t : song.tracks) {
            if (static_cast<int>(t.role) != role) continue;
            r.parts.push_back(t.name);
            r.notes += static_cast<int>(t.notes.size());
            r.song.tracks.push_back(t);
        }
        if (!r.parts.empty()) out.push_back(std::move(r));
    }
    return out;
}

Json roleMetricsJson(const Composition& song) {
    Json list = Json::array();
    for (const auto& r : roleOnlySongs(song)) {
        Json o = Json::object();
        o["role"] = Json(r.role);
        Json parts = Json::array();
        for (const auto& p : r.parts) parts.push(Json(p));
        o["parts"] = parts;
        o["notes"] = Json(r.notes);
        o["rules"] = Json("default");  // --melody-track, --weights and --brief act on the song-wide output only
        Json metrics = Json::object();
        const auto values = listedMetricValues(r.song);
        for (const auto& m : values) metrics[m.id] = listedMetricEntry(m);
        o["metricCount"] = Json(static_cast<std::int64_t>(values.size()));
        o["metrics"] = metrics;
        list.push(o);
    }
    return list;
}

}  // namespace mg::analysis
