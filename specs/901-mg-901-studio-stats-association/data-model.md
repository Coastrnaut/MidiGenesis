# Data Model: `studio stats association` (MG-901)

## AssociationParams (closed object; `--params` merged with `--data FILE`)

| field | methods | rule |
|---|---|---|
| method | all | spearman, kendall, icc, auc, cliff, kappa, cluster_mean_t, matrix, mtmm |
| x, y | spearman, kendall | lists of finite numbers (no booleans) |
| pair_clusters | spearman, kendall (per cluster, lists of [x, y] pairs; stats.py `clusters=`) | |
| clusters | cluster_mean_t (lists of values) | |
| interval | spearman, kendall | boolean; bootstrap row |
| groups | icc | list of lists of values |
| high, low | auc, cliff | lists of values |
| songs | auc, cliff | list of [high_values, low_values] |
| rater1, rater2 | kappa | lists of strings or of integers |
| mu | cluster_mean_t | number, default 0.0 |
| table | matrix, mtmm | {metric: {song: number or null}} |
| records | matrix, mtmm | [{song, metric, value}] (instead of table) |
| pearson, effective_number, ci | matrix | booleans |
| max_unknown | matrix | number in [0, 1], default 0.2 |
| min_abs_rho | matrix | number in [0, 1], default 0.8 |
| traits, methods | mtmm | {metric: string} |
| resamples, seed, level | rows | integer >= 1 (10000), integer >= 0 (20261203), (0, 1) (0.95) |

## AssociationResult (mg.stats.association/1)

`schema`, `method`, `overrides` ({NAME: {registered, given}}) and per method:

- spearman/kendall: `estimate`, `n`, `row` (with interval or clusters).
- icc: `row`.
- auc/cliff: `estimate` or `known_groups`.
- kappa: `kappa` (stats.py dict).
- cluster_mean_t: `test` (stats.py dict).
- matrix: `matrix`, and `effective_number`, `linkage` ([[members_a, members_b, height]]), `clusters` ([[members]]),
  `effective_number_ci`.
- mtmm: `mtmm`.
