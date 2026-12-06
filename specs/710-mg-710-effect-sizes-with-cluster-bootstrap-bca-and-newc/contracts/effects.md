# Contract: effect functions in scripts/experiments/stats.py

Resampling (defaults resamples 10,000, seed 20261203, level 0.95):
- `percentile_bootstrap_ci(units, stat, ...) -> row` method `percentile_bootstrap_ci`
- `cluster_bootstrap_ci(clusters, stat, ...) -> row` method `cluster_bootstrap_ci`
- `bca_ci(units, stat, ..., clusters=None) -> row` method `bca_ci (sensitivity only)`, fields bias, acceleration

Effects (each returns an effect row; `clusters` optional where resampled):
- `hodges_lehmann(diffs)`, `hodges_lehmann_two_sample(x, y)` (interval by percentile bootstrap)
- `rank_biserial_row(diffs, clusters=None)` (zeros = count of zero differences)
- `risk_difference(k1, n1, k2, n2)` Newcombe hybrid score; `paired_risk_difference(a, b, c, d)` Newcombe paired
- `clopper_pearson(k, n, level)` -> (low, high); `mcnemar_odds_ratio(b, c)`
- `spearman_row(x, y, clusters=None)`, `kendall_row(x, y, clusters=None)`
- `icc1(groups)` with components {between, within}

Unchanged: `bootstrap_ci`, `bootstrap_rank_biserial`, `spearman_bootstrap_ci` results (bit-identical).
