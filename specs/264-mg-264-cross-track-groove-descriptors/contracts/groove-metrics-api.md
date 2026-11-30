# Contract: groove family (`midigenesis/analysis/metric_registry.h`)

```cpp
std::vector<MetricValue> computeGrooveDescriptors(const Composition& c, const RhythmSettings& s);  // five, registry order
```

- Five specs appended after `rhythm.ext`; `metricCount()` = 79.
- `computeExtendedMetrics(c)` uses `rhythmSettingsFrom(c)` for the grid-based descriptors.
- `styleTargets()` gains `house`, `funk`, `rock`, `hiphop` rows for the five groove metrics; `interpretMetric(v, genre)` applies them (style source metadata `analysis.style`).
- `metric_tool dump` adds per-track `channel` and top-level `tempos` [{tick, micros}] (additive).
