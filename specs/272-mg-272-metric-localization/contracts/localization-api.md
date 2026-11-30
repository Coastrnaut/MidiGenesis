# Contract: `midigenesis/analysis/localization.h`

```cpp
Result<MetricLocalization> localizeMetric(const Composition& c, const std::string& metricId, const LocalizationOptions& o = {});
```

- Pure, deterministic; `c` is never modified; `global` equals the `computeAllMetrics(c)` entry for `metricId`.
- Internal: `detail::computeFamilyMetrics(c, family)` = the values of one round-2 family (the same function
  `computeExtendedMetrics` calls, with the same settings read from the composition); audio not dispatched.
- `metric_tool localize <fixture> <metric>` prints JSON `{metric, global:{value, unknown}, slices:[{kind, index, startBar, endBar, startTick, endTick, track, unknown, value, raw, deviation, noteCount}], flagged:[{slice, confidence, suggestion}]}`.
