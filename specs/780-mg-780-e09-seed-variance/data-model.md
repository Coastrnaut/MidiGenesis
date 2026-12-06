# Data model: E09

- Cell: brief (main-01..24), seed (20261203..20261222), composite (number or missing), values (metric id -> number or
  null).
- per-metric.json: {seeds, briefs, metrics: [{id, icc, seed_sd, known, briefs_used, reason}]} sorted by id.
- result: outcome; primary {metric, estimate, interval, n_briefs, n_seeds, method, mde: not_applicable ...};
  secondary {metrics_reported, metrics_icc_ge_0_5, seed_insensitive_briefs, related_pair_sensitivity, objectives};
  coverage (not_estimable only).
