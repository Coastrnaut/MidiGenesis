# Contract: tension family (`midigenesis/analysis/metric_registry.h`)

```cpp
struct TensionWindow {
    int bar = 0; Tick start = 0; Tick end = 0;
    double soundingTicks = 0;        // overlap time of pitched notes with the bar
    double cx = 0, cy = 0;           // duration-weighted circle-of-fifths centroid
    double dispersion = 0;           // 1 - |c|
    double keyDistance = 0;          // |c - tonic-triad centroid of the local key|
    double tension = 0;              // (keyDistance / 2 + dispersion) / 2, tonal tension proxy
};
std::vector<TensionWindow> tonalTensionCurve(const Composition& c);  // non-empty bars, bar order
```

- Five specs appended after `voice`; `metricCount()` = 68.
- `metric_tool dump` adds `ppq`, `meters` [{bar, numerator, denominator}], `key_changes` [{bar, tonic, scale}] and per section `start_bar`, `bars`, `tension` (additive; existing fields unchanged).
