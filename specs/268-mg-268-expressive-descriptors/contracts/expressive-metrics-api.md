# Contract: expressive family (`midigenesis/analysis/metric_registry.h`)

```cpp
std::vector<MetricValue> computeExpressiveDescriptors(const Composition& c);  // six, registry order
```

- Six specs appended after `development`; `metricCount()` = 103; frozen baseline unchanged; dump unchanged.
- Internal: `detail::melodyPhrases(c)` (MG-266 rule) shared by `phraseLengths` and the phrase-end descriptor; `phraseLengths` output unchanged.
