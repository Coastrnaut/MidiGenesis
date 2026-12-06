# Data model: MG-718

- Known-groups input: list of `(song, high_values[], low_values[])`. Output rows (effect_row shape): `effect`
  (`auc` | `cliffs_delta`), `estimate`, `interval`, `method` `cluster_bootstrap_ci`, `n_units` (values), `n_clusters` (songs).
- Level rows: `(song, level, value)`; output `{rho_row, violations, violation_pairs, dead_zones[[l, l+1]], n_songs, direction}`.
- Song table: `{metric: {song: value|None}}`.
- Matrix: `{metrics[], rho[[...]], n[[...]], excluded: [{metric, reason, unknown_share}], pearson[[...]]}`.
- Effective number: `{participation_ratio, kaiser, clusters_08, eigenvalues[]}` and its interval row.
- MTMM: `{convergent_mean, htmm_mean, hthm_mean, criteria: {c1..c4: {passed, total}|{mean_rho}|not_estimable}, pairs: {...counts}}`.
