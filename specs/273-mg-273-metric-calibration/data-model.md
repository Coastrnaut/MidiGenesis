# Data model: MG-273

- **CalibrationSplit**: Calibration, HeldOut.
- **CalibrationReference**: id (unique), style, split, provenance (non-empty; built-in: "synthetic original fixture (MG-273); not a corpus; no human ratings"), composition.
- **TargetDistribution**: style, metricId, total, known (calibration part), min, max, mean, q10, q25, q50, q75, q90, sufficient (known >= 5), low, high (band, only when sufficient), confidence (0..1), heldOutKnown, heldOutInside, heldOutCoverage (optional; none when heldOutKnown = 0 or insufficient), calibrationValues / heldOutValues (known values, reference order; for audit and the oracle).
- **CalibrationProfile**: styles (sorted), metricIds (symbolic, registry order), targets (style order, then registry order), calibrationPieces, heldOutPieces, pooled heldOutCoverage, notCalibrated (audio ids with reason), note (labels and limitations).
- **Perturbation**: Transpose, Tempo, Velocity, Thin.
- **SweepRow**: metricId, values per step (optional), maxAbsChange, classification ("invariant" | "sensitive" | "unknown").
- **SensitivitySweep**: perturbation, steps, rows (registry order, symbolic metrics).

Errors: `calibration.empty_reference`, `calibration.duplicate_reference`, `calibration.bad_options`.
