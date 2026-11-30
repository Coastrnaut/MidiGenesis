# Contract: interval family

- Six `MetricSpec` entries appended after the pitch family, in data-model order; `metricCount()` = 51.
- Returned by `computeExtendedMetrics` / `computeAllMetrics` in registry order; no new public functions.
- `metric_tool dump` already exports the values; the oracle compares raw values (1e-9) and unknown flags.
