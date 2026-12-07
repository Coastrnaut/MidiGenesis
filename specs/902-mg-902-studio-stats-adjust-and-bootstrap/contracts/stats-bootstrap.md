# Contract: `studio stats bootstrap`

```text
midigenesis_studio_core studio stats bootstrap --params '{"method": "percentile", "units": [...]}' [--statistic median] [--resamples N] [--seed S] [--level L] [--json]
midigenesis_ws studio stats bootstrap ...   (same catalog entry)
```

- Side effect read; no song; exit codes 0, 1 (`studio.stats.oracle_error`), 2 (`studio.usage.params`,
  `studio.usage.data`). Envelope mg.studio.cli/1, `result` = BootstrapResult (data-model.md).
- Assembly: `row` = stats.percentile_bootstrap_ci(units, stat, resamples, seed, level, effect) |
  stats.cluster_bootstrap_ci(clusters, stat, ...) | stats.bca_ci(units, stat, resamples, seed, level, clusters, effect);
  stat = stats.mean or stats.median; tuples as lists, NaN/inf null; overrides for resamples and seed.
- Examples: `--params '{"method": "percentile", "units": [1, 2, 3, 4]}' --resamples 200` exit 0;
  `--params '{"method": "percentile", "clusters": [[1]]}'` exit 2.
