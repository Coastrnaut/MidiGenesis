# Contract: texture family (`midigenesis/analysis/metric_registry.h`)

```cpp
std::vector<MetricValue> computeTextureDescriptors(const Composition& c);  // seven, registry order
std::vector<double> textureDensityCurve(const Composition& c);             // onsets per quarter note, bars 0..last onset bar; empty without notes
```

- Seven specs appended after `groove`; `metricCount()` = 86; `computeMetrics()`, `metricCatalog()` and the composite unchanged.
- `computeExtendedMetrics(c)` appends the seven values after the groove family.
- `styleTargets()` gains 12 rows (common_practice, pop_rock, electronic x 4 texture metrics); `interpretMetric` applies them; values never depend on style.
- `metric_tool dump` needs no change (notes, roles, meters and ppq are already dumped).
