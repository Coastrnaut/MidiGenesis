#pragma once
// MG-276 evaluation visualization data (computation only; presentation lives in the studio GUI). Builds the
// transposition-normalized bar self-similarity matrix (MG-266), the per-bar tonal tension proxy (MG-262) and an
// energy proxy, a per-track breakdown of selected symbolic metrics, and metric-by-metric candidate differences,
// with deterministic JSON and CSV exports. Values are estimates of measurable properties, never quality. Qt-free.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"

namespace mg::analysis {

inline constexpr const char* kEvaluationViewSchemaVersion = "mg.evaluation_view.v1";

struct CurvePoint {
    int bar = 0;
    std::optional<double> value;  // nullopt: no material in the bar
};

struct TrackBreakdown {
    int track = 0;               // track index
    std::string name;
    std::string role;
    std::size_t notes = 0;
    std::vector<MetricValue> metrics;  // breakdown metric ids order; computed on the track's notes only
};

struct EvaluationView {
    int bars = 0;                                     // bars 0..bars-1 (meter map, up to the last note end)
    std::vector<std::vector<double>> selfSimilarity;  // B x B (formSelfSimilarityMatrix), empty without pitched onsets
    std::vector<CurvePoint> tension;                  // per bar; tonalTensionCurve tension (0..1)
    std::vector<CurvePoint> energy;                   // per bar; onsets per quarter x mean velocity / 127, scaled by the max bar
    double energyScaleRaw = 0.0;                      // MG-1438: the max bar's raw value (the denominator); 0 when no material
    std::optional<int> energyScaleBar;                // MG-1438: that bar (0-based, first of equals); unset when no material
    std::vector<std::string> breakdownMetricIds;
    std::vector<TrackBreakdown> tracks;               // tracks with at least one note
    std::string note;
};

// Default breakdown metrics (registered symbolic ids).
std::vector<std::string> defaultBreakdownMetrics();

// Errors: evaluation.unknown_metric (unregistered id), evaluation.unsupported_family (audio descriptor).
Result<EvaluationView> buildEvaluationView(const Composition& c, const std::vector<std::string>& breakdownMetricIds = defaultBreakdownMetrics());

struct CandidateDifference {
    std::string metricId;
    std::optional<double> a, b;     // normalized values (nullopt = unknown or missing)
    std::optional<double> delta;    // b - a when both known
};
// Union of ids in a's order then b's extra ids; sorted by |delta| descending, then id; rows with unknowns last.
std::vector<CandidateDifference> candidateDifferences(const std::vector<MetricValue>& a, const std::vector<MetricValue>& b);

std::string evaluationViewJson(const EvaluationView& v);
// Long CSV: kind,row,column,value with kinds similarity (bar,bar), tension (bar,), energy (bar,),
// track_metric (track name,metric id); empty value = unknown. RFC 4180 quoting.
std::string evaluationViewCsv(const EvaluationView& v);
std::string differencesJson(const std::vector<CandidateDifference>& d, const std::string& nameA, const std::string& nameB);
std::string differencesCsv(const std::vector<CandidateDifference>& d);  // metric,a,b,delta
// Rows in the long evaluationViewCsv format, no header: difference,<metric>,a|b|delta,<value>.
std::string differencesLongCsv(const std::vector<CandidateDifference>& d);

}  // namespace mg::analysis
