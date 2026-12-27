# Data model: MG-2417

## calibration_distribution (evaluate.metrics item, only with calibration_detail)
- `sufficient` bool, `known` int, `total` int; when sufficient also `min`, `q10`, `q25`, `q50`, `q75`, `q90`, `max`,
  `band_low`, `band_high`, `band_degenerate` bool, `held_out_coverage` number|null. Values copied from the profile.

## reference_set (screen report, only with recordReferenceSet)
- `count` int; `sources[]` {label, provenance, version} sorted by label; `digest` "sha256:<64 hex>" over
  `label\tprovenance\tversion\n` lines in that order; `threshold` number; `threshold_status` "uncalibrated" | "caller_set".

## Errors
- `mcp.evaluate.calibration_needs_style`: calibration_detail without style.
