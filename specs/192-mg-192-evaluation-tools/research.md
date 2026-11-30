# Research: MG-192 Evaluation tools

## D1 Validity before measurement
- **Decision**: measuring tools run `validateComposition(score)` and refuse on any Error diagnostic (`mcp.evaluate.invalid_score`,
  first three messages). The hard gate (validation + optional roles, length, ranges, lock reference) is its own tool and never refuses.
- **Rationale**: metrics on a structurally broken score are meaningless; refusing is the honest answer. Gate options (roles, ranges)
  are conformance checks, not validity, so they never block measurement.

## D2 Assessment record
- **Decision**: fixed `assessment` {`aesthetic_judgement`: false, `statement`} on every measuring result; descriptions repeat it.
  Unknown metric values omit `value` and carry `unknown: true`.
- **Rationale**: constitution VI; acceptance "no aesthetic certainty claim".

## D3 Interpretation
- **Decision**: `style` optional; when the calibration profile has a sufficient target for (style, metric) use
  `interpretCalibrated` (`fit_source: calibrated`, band low/high), else `interpretMetric` (`fit_source: advisory`). Profile built once
  per process from `syntheticCalibrationSet()` (function-local static, thread-safe initialization). Accepted styles: union of
  `styleNames()` and calibrated styles.

## D4 Candidate lock reference
- **Decision**: gating a candidate uses its project's open score as `lockReference`.

## D5 Comparison
- **Decision**: values of both versions from `computeSymbolicMetrics`; rows from `candidateDifferences(a, b)` (optionally filtered by
  `ids`); objectives map to `analysis::Objective`; per objective `objectiveValue` for a and b; relation: `a_dominates` /
  `b_dominates` via `objectiveDominates` (incomparable policy), `equal` when both value vectors are known and equal, else
  `incomparable`. Validation: `low <= high`, metric registered (non-audio), weight 0..100 (schema).

## D6 Uncertainty
- **Decision**: `sensitivitySweep(score, perturbation, steps)` rows filtered by `ids`; `confidence` summary over the unperturbed
  symbolic metrics (known, unknown, mean and min confidence of known values).
