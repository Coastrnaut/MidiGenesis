// MG-276 evaluation visualization data (see evaluation_view.h). Reuses the registered computations: MG-266
// self-similarity, MG-262 tension curve, MG-273 symbolic metric vector on per-track copies. Qt-free.
#include "midigenesis/analysis/evaluation_view.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>

#include "midigenesis/analysis/calibration.h"

namespace mg::analysis {

std::vector<std::string> defaultBreakdownMetrics() {
    return {"pitch.range_semitones", "pitch.class_entropy_weighted", "interval.mean_abs", "rhythm.onset_entropy",
            "rhythm.syncopation", "texture.polyphony_mean", "expressive.dynamic_range", "harmony.dissonance_rate"};
}

namespace {
std::string num(double v) {
    char b[40];
    std::snprintf(b, sizeof b, "%.6g", v);
    return b;
}
std::string csvCell(const std::string& s) {
    if (s.find_first_of(",\"\n\r") == std::string::npos) return s;
    std::string o = "\"";
    for (char c : s) { if (c == '"') o += '"'; o += c; }
    return o + "\"";
}
Json opt(const std::optional<double>& v) { return v ? Json(*v) : Json(); }
std::string optCsv(const std::optional<double>& v) { return v ? num(*v) : std::string(); }
}  // namespace

Result<EvaluationView> buildEvaluationView(const Composition& c, const std::vector<std::string>& ids) {
    for (const auto& id : ids) {
        const MetricSpec* s = findMetricSpec(id);
        if (!s) return Result<EvaluationView>::fail("evaluation.unknown_metric", "metric '" + id + "' is not registered");
        if (s->family == "audio") return Result<EvaluationView>::fail("evaluation.unsupported_family", "audio descriptor '" + id + "' describes a render, not a track breakdown");
    }
    EvaluationView v;
    v.breakdownMetricIds = ids;
    Tick last = 0;
    bool any = false;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) if (n.duration > 0) { last = std::max(last, n.end()); any = true; }
    v.bars = any ? c.timeMap.tickToBar(last - 1).bar + 1 : 0;
    v.selfSimilarity = formSelfSimilarityMatrix(c);
    v.bars = std::max(v.bars, static_cast<int>(v.selfSimilarity.size()));
    std::map<int, double> tension;
    for (const auto& w : tonalTensionCurve(c)) tension[w.bar] = w.tension;
    std::vector<double> onsets(static_cast<std::size_t>(v.bars), 0.0), velSum(static_cast<std::size_t>(v.bars), 0.0);
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) {
            if (n.duration <= 0) continue;
            int b = c.timeMap.tickToBar(n.start).bar;
            if (b < 0 || b >= v.bars) continue;
            onsets[static_cast<std::size_t>(b)] += 1.0;
            velSum[static_cast<std::size_t>(b)] += n.velocity;
        }
    std::vector<double> raw(static_cast<std::size_t>(v.bars), 0.0);
    double mx = 0.0;
    for (int b = 0; b < v.bars; ++b) {
        const auto i = static_cast<std::size_t>(b);
        const double quarters = static_cast<double>(c.timeMap.ticksPerBar(b)) / c.timeMap.ppq();
        if (onsets[i] > 0 && quarters > 0) raw[i] = (onsets[i] / quarters) * (velSum[i] / onsets[i] / 127.0);
        if (raw[i] > mx) {
            mx = raw[i];
            v.energyScaleBar = b;  // MG-1438: the first busiest bar
        }
    }
    v.energyScaleRaw = mx;
    for (int b = 0; b < v.bars; ++b) {
        auto it = tension.find(b);
        v.tension.push_back({b, it == tension.end() ? std::nullopt : std::optional<double>(it->second)});
        v.energy.push_back({b, mx > 0 ? std::optional<double>(raw[static_cast<std::size_t>(b)] / mx) : std::optional<double>(0.0)});
    }
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        const auto& t = c.tracks[ti];
        if (t.notes.empty()) continue;
        Composition part = c;
        for (std::size_t k = 0; k < part.tracks.size(); ++k) if (k != ti) part.tracks[k].notes.clear();
        TrackBreakdown tb;
        tb.track = static_cast<int>(ti);
        tb.name = t.name.empty() ? roleName(t.role) : t.name;
        tb.role = roleName(t.role);
        tb.notes = t.notes.size();
        if (ids.empty()) {  // no metric asked for: nothing to compute per track
            v.tracks.push_back(std::move(tb));
            continue;
        }
        auto all = computeSymbolicMetrics(part);
        for (const auto& id : ids)
            for (const auto& m : all) if (m.id == id) { tb.metrics.push_back(m); break; }
        v.tracks.push_back(std::move(tb));
    }
    v.note = "Self-similarity, tension and energy are proxies of measurable properties (tension: circle-of-fifths proxy, MG-262; energy: onset "
             "density x mean velocity, scaled to the busiest bar); per-track values recompute registered metrics on one track's notes. "
             "None of them is a quality judgement.";
    return v;
}

std::vector<CandidateDifference> candidateDifferences(const std::vector<MetricValue>& a, const std::vector<MetricValue>& b) {
    std::vector<CandidateDifference> out;
    auto find = [](const std::vector<MetricValue>& v, const std::string& id) -> std::optional<double> {
        for (const auto& m : v) if (m.id == id) return m.unknown ? std::nullopt : std::optional<double>(m.value);
        return std::nullopt;
    };
    std::vector<std::string> ids;
    for (const auto& m : a) if (std::find(ids.begin(), ids.end(), m.id) == ids.end()) ids.push_back(m.id);
    for (const auto& m : b) if (std::find(ids.begin(), ids.end(), m.id) == ids.end()) ids.push_back(m.id);
    for (const auto& id : ids) {
        CandidateDifference d;
        d.metricId = id;
        d.a = find(a, id);
        d.b = find(b, id);
        if (d.a && d.b) d.delta = *d.b - *d.a;
        out.push_back(d);
    }
    std::stable_sort(out.begin(), out.end(), [](const CandidateDifference& x, const CandidateDifference& y) {
        if (x.delta.has_value() != y.delta.has_value()) return x.delta.has_value();
        if (x.delta && std::abs(*x.delta) != std::abs(*y.delta)) return std::abs(*x.delta) > std::abs(*y.delta);
        return x.metricId < y.metricId;
    });
    return out;
}

std::string evaluationViewJson(const EvaluationView& v) {
    Json root = Json::object();
    root[std::string("schema")] = kEvaluationViewSchemaVersion;
    root[std::string("note")] = v.note;
    root[std::string("bars")] = v.bars;
    JsonArray ssm;
    for (const auto& row : v.selfSimilarity) {
        JsonArray r;
        for (double x : row) r.push_back(Json(x));
        ssm.push_back(Json(std::move(r)));
    }
    root[std::string("self_similarity")] = Json(std::move(ssm));
    auto curve = [](const std::vector<CurvePoint>& c) {
        JsonArray a;
        for (const auto& p : c) {
            Json j = Json::object();
            j[std::string("bar")] = p.bar;
            j[std::string("value")] = opt(p.value);
            a.push_back(j);
        }
        return Json(std::move(a));
    };
    root[std::string("tension")] = curve(v.tension);
    root[std::string("energy")] = curve(v.energy);
    JsonArray ids;
    for (const auto& id : v.breakdownMetricIds) ids.push_back(Json(id));
    root[std::string("breakdown_metrics")] = Json(std::move(ids));
    JsonArray tracks;
    for (const auto& t : v.tracks) {
        Json j = Json::object();
        j[std::string("track")] = t.track;
        j[std::string("name")] = t.name;
        j[std::string("role")] = t.role;
        j[std::string("notes")] = static_cast<std::int64_t>(t.notes);
        JsonArray ms;
        for (const auto& m : t.metrics) {
            Json jm = Json::object();
            jm[std::string("id")] = m.id;
            jm[std::string("value")] = m.unknown ? Json() : Json(m.value);
            jm[std::string("unknown")] = m.unknown;
            jm[std::string("confidence")] = m.confidence;
            ms.push_back(jm);
        }
        j[std::string("metrics")] = Json(std::move(ms));
        tracks.push_back(j);
    }
    root[std::string("tracks")] = Json(std::move(tracks));
    return root.dump(1) + "\n";
}

std::string evaluationViewCsv(const EvaluationView& v) {
    std::string s = "kind,row,column,value\n";
    for (std::size_t i = 0; i < v.selfSimilarity.size(); ++i)
        for (std::size_t j = 0; j < v.selfSimilarity[i].size(); ++j)
            s += "similarity," + std::to_string(i) + "," + std::to_string(j) + "," + num(v.selfSimilarity[i][j]) + "\n";
    for (const auto& p : v.tension) s += "tension," + std::to_string(p.bar) + ",," + optCsv(p.value) + "\n";
    for (const auto& p : v.energy) s += "energy," + std::to_string(p.bar) + ",," + optCsv(p.value) + "\n";
    for (const auto& t : v.tracks)
        for (const auto& m : t.metrics)
            s += "track_metric," + csvCell(t.name) + "," + csvCell(m.id) + "," + (m.unknown ? std::string() : num(m.value)) + "\n";
    return s;
}

std::string differencesJson(const std::vector<CandidateDifference>& d, const std::string& nameA, const std::string& nameB) {
    Json root = Json::object();
    root[std::string("schema")] = kEvaluationViewSchemaVersion;
    root[std::string("a")] = nameA;
    root[std::string("b")] = nameB;
    root[std::string("note")] = "delta = b - a on the normalized scale; a difference, not a preference.";
    JsonArray rows;
    for (const auto& x : d) {
        Json j = Json::object();
        j[std::string("metric")] = x.metricId;
        j[std::string("a")] = opt(x.a);
        j[std::string("b")] = opt(x.b);
        j[std::string("delta")] = opt(x.delta);
        rows.push_back(j);
    }
    root[std::string("differences")] = Json(std::move(rows));
    return root.dump(1) + "\n";
}

std::string differencesCsv(const std::vector<CandidateDifference>& d) {
    std::string s = "metric,a,b,delta\n";
    for (const auto& x : d) s += csvCell(x.metricId) + "," + optCsv(x.a) + "," + optCsv(x.b) + "," + optCsv(x.delta) + "\n";
    return s;
}

std::string differencesLongCsv(const std::vector<CandidateDifference>& d) {
    std::string s;
    for (const auto& x : d) {
        const std::string m = csvCell(x.metricId);
        s += "difference," + m + ",a," + optCsv(x.a) + "\n";
        s += "difference," + m + ",b," + optCsv(x.b) + "\n";
        s += "difference," + m + ",delta," + optCsv(x.delta) + "\n";
    }
    return s;
}

}  // namespace mg::analysis
