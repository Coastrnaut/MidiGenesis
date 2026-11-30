# Contract: harmonic family (`midigenesis/analysis/metric_registry.h`)

```cpp
struct HarmonicSettings { std::vector<int> tensions; };
HarmonicSettings harmonicSettingsFrom(const Composition& c);     // metadata "analysis.tensions"
std::vector<MetricValue> computeHarmonicDescriptors(const Composition& c, const HarmonicSettings& s);  // six values, registry order
```

- Six specs appended after the interval family; `metricCount()` = 57.
- `computeExtendedMetrics(c)` = pitch + interval + `computeHarmonicDescriptors(c, harmonicSettingsFrom(c))`.
- Baseline `computeMetrics` ignores tension settings.
