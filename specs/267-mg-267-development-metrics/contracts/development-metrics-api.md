# Contract: development family (`midigenesis/analysis/metric_registry.h`)

```cpp
std::vector<std::string> developmentCellClasses(const Composition& c);  // per later cell: repeat, augmentation, diminution, inversion, retrograde, retrograde_inversion, variation, other
std::vector<Tick> motifReturnTicks(const Composition& c);              // onsets of every exact (transposed) occurrence of the opening motif
std::vector<MetricValue> computeDevelopmentDescriptors(const Composition& c);  // five, registry order
```

- Five specs appended after `form`; `metricCount()` = 97; frozen baseline unchanged; dump unchanged.
