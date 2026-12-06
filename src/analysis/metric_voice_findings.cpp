// MG-742 (R6-216) metric reading of the voice.* rate metrics (stub until the detail:: helpers move; test-first).
#include "midigenesis/theory/checkers.h"

namespace mg::theory {

const std::vector<std::string>& metricVoiceRuleIds() {
    static const std::vector<std::string> ids = {"metric.voice.parallel_fifths", "metric.voice.parallel_octaves_unisons",
                                                 "metric.voice.crossing", "metric.voice.spacing_wide",
                                                 "metric.voice.unresolved_leading_tone", "metric.voice.unresolved_seventh"};
    return ids;
}

MetricReport checkVoiceLeadingMetric(const Composition&) { return {}; }

}  // namespace mg::theory
