# Data model: MG-802 (E46)

- Census: `{n, report (mg.bench.v1), status: observed|excluded:<reason>|refused:<code>}`.
- Cell row (cells.tsv): census, bars, tracks, notes, stage, median_ms, p95_ms, samples.
- Slope: `{stage, slopes: [census1, census2], range: [min, max], cells_used, left_out: [...]}`.
- Result: outcome, primary {metric, estimate, range, n_units, mde}, secondary {stage_slopes, stage_share,
  repeat_ratio, engines, peak_working_set, point_160x8, metric_set_ablation, realism_points, slope_above_1, labels},
  coverage.
