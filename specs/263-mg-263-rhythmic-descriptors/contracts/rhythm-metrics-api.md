# Contract: rhythm.ext family (`midigenesis/analysis/metric_registry.h`)

```cpp
struct RhythmSettings { double swing = 0.5; };
RhythmSettings rhythmSettingsFrom(const Composition& c);                 // metadata "analysis.swing"
std::vector<MetricValue> computeRhythmDescriptors(const Composition& c, const RhythmSettings& s);  // six, registry order
int metricLevel(int numerator, int denominator, int slot);              // 0 = bar start; -1 if slot outside the bar / bad meter
std::map<int, int> interOnsetHistogram(const Composition& c, const RhythmSettings& s);  // IOI in sixteenths -> count
```

- Six specs appended after `tension`; `metricCount()` = 74.
- `computeExtendedMetrics(c)` uses `rhythmSettingsFrom(c)`.
- `metric_tool dump` adds `metadata` (string map), additive.
