// MG-623 song family (stub: implemented test-first).
#include "metric_families.h"

namespace mg::analysis {
namespace detail {
std::vector<MetricSpec> songSpecs() { return {}; }
std::vector<MetricValue> computeSongMetrics(const Composition&) { return {}; }
}  // namespace detail
std::vector<TrackChordFit> melodyChordFitByTrack(const Composition&, const HarmonicSettings&) { return {}; }
std::vector<SongSegment> songContrastSegments(const Composition&) { return {}; }
std::vector<MetricValue> computeSongDescriptors(const Composition& c) { return detail::computeSongMetrics(c); }
}  // namespace mg::analysis
