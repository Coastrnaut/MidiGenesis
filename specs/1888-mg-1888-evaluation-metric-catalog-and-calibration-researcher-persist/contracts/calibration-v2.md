# Contract: richer calibration set (MG-1888)

```text
std::vector<CalibrationReference> richCalibrationSet();   // original pieces first, then their variants
bool degenerateBand(const TargetDistribution& t);
struct StyleFit { TargetFit fit; bool calibrated; bool degenerate; const TargetDistribution* target; };
StyleFit styleFit(const MetricValue& v, const CalibrationProfile& p, const std::string& style);
```

- `syntheticCalibrationSet()` unchanged (v1).
- styleFit: target = findTarget(p, style, v.id); degenerate = target && degenerateBand(*target);
  fit = degenerate ? interpretMetric(v, style) : interpretCalibrated(v, p, style); calibrated = target sufficient && !degenerate.
- MCP evaluate.metrics / metrics.styles: profile = calibrateMetrics(richCalibrationSet()); output fields unchanged
  (band_low, band_high, band_degenerate, fit, fit_source, degenerate_bands, degenerate_metric_ids).

Test `evaluation.calibration_degenerate_bands` prints `calibration_degenerate_check: OK`.
