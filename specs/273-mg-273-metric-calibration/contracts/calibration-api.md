# Contract: `midigenesis/analysis/calibration.h`

```cpp
std::vector<CalibrationReference> syntheticCalibrationSet();
Result<CalibrationProfile> calibrateMetrics(const std::vector<CalibrationReference>& refs);
const TargetDistribution* findTarget(const CalibrationProfile& p, const std::string& style, const std::string& metricId);
std::optional<double> calibratedFit(const MetricValue& v, const TargetDistribution& t);
std::optional<double> calibratedFitValue(double normalized, const TargetDistribution& t);
TargetFit interpretCalibrated(const MetricValue& v, const CalibrationProfile& p, const std::string& style);
double quantile7(std::vector<double> sorted, double p);  // Hyndman-Fan definition 7; requires non-empty
Result<SensitivitySweep> sensitivitySweep(const Composition& c, Perturbation kind, int steps);
std::string calibrationReportJson(const CalibrationProfile& p);
std::string perturbationName(Perturbation k);
std::vector<MetricValue> computeSymbolicMetrics(const Composition& c);  // registry order, audio excluded; equals computeAllMetrics minus audio
std::string splitName(CalibrationSplit s);
```

- Pure and deterministic; inputs never modified; bands use calibration-split values only.
- `metric_tool calibrate` prints `calibrationReportJson(calibrateMetrics(syntheticCalibrationSet()))`:
  `{schema:"mg.calibration.v1", note, styles, calibration_pieces, held_out_pieces, held_out_coverage,
  not_calibrated:[ids], targets:[{style, metric, total, known, sufficient, q10, q25, q50, q75, q90, mean, low, high,
  confidence, held_out_known, held_out_inside, held_out_coverage, calibration_values, held_out_values}]}`
  (`low`/`high`/coverage are null when not applicable).
