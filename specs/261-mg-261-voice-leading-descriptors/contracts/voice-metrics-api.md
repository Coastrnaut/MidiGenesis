# Contract: voice family and style targets (`midigenesis/analysis/metric_registry.h`)

```cpp
// Minimal total circular pitch-class displacement (semitones) between two pitch-class sets (values taken mod 12,
// duplicates removed). Smaller set maps injectively into the larger; unmatched pcs of the larger set add the
// distance to their nearest pc in the smaller set. nullopt when either set is empty.
std::optional<double> voiceLeadingAssignmentCost(const std::vector<int>& a, const std::vector<int>& b);

struct StyleTarget { std::string style; std::string metricId; double low; double high; std::string rationale; };
const std::vector<StyleTarget>& styleTargets();            // documented advisory table
std::vector<std::string> styleNames();                     // sorted unique
std::optional<StyleTarget> findStyleTarget(const std::string& style, const std::string& metricId);
enum class TargetFit { Unknown, Below, Within, Above };
std::string targetFitName(TargetFit f);
TargetFit interpretMetric(const MetricValue& v, const std::string& style);  // style range, else registry range
std::string styleFrom(const Composition& c);               // metadata "analysis.style", "" if absent
```

- Six specs appended after `harmony.ext`; `metricCount()` = 63.
- `computeExtendedMetrics(c)` appends the six voice values in registry order.
- Styles never alter raw/normalized values; baseline untouched.
