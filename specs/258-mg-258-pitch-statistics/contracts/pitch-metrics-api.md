# Contract: pitch family

- Registry: six `MetricSpec` entries appended after the 39 baseline entries, in the order of data-model.md; `metricCount()` = 45.
- `computeExtendedMetrics(c)` / `computeAllMetrics(c)` return the six values in registry order.
- `std::optional<double> registerHistogramDistance(const Composition& a, const Composition& b);` in `midigenesis/analysis/metric_registry.h`.
- `metric_tool dump <fixture-name>`: exit 0 with JSON on stdout (see data-model), exit 2 for an unknown fixture.
- CTest `oracle.metric_families`: `python -I tests/oracles/metric_family_oracle.py <metric_tool>`; exit 0 = no mismatch.
