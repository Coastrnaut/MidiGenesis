# Contract: form family (`midigenesis/analysis/metric_registry.h`)

```cpp
inline constexpr int kFormMaxBars = 256;
std::vector<std::vector<double>> formSelfSimilarityMatrix(const Composition& c);  // B x B, B <= 256; empty without pitched onsets
std::vector<std::pair<int, double>> formNoveltyCurve(const Composition& c);        // (boundary bar i, N(i)), 2 <= i <= B-2
std::vector<double> phraseLengths(const Composition& c);                           // melody-line phrases, quarter notes
std::vector<MetricValue> computeFormDescriptors(const Composition& c);             // six, registry order
```

- Six specs appended after `texture`; `metricCount()` = 92; frozen baseline unchanged.
- `computeExtendedMetrics(c)` appends the six values after the texture family.
- No dump change (sections with start_bar/bars, meters, ppq and notes are already dumped).
