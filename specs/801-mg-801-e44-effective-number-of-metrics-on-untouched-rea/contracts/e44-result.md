# Contract: E44 result (runner `analyze(ctx)` return)

```text
outcome: support | not_estimable
reason: text (not_estimable only)
primary:
  metric: "participation ratio of the Spearman matrix over untouched realisations"
  estimate, interval [lo, hi], level 0.95, method "cluster_bootstrap_ci (songs, then realisations)",
  resamples 10000, seed 20261203, undefined, n_metrics, n_registry, n_columns, n_realisations, n_songs,
  mde "not_applicable: descriptive census (no test)"
secondary:
  eigenvalues, kaiser, components_80, components_90, clusters, partners, excluded,
  control {metric, rho, clustered, holds}, null {shuffles, median, p2_5, p97_5, seed},
  stability [{seed, n, clusters, rand_index}], recorded_plans {status, ...}
coverage: [{arm: "song|seed", status}]
```

Files in the run folder: `realisations.json` (every realisation row), `matrix.json` (metrics, rho, pair counts).
