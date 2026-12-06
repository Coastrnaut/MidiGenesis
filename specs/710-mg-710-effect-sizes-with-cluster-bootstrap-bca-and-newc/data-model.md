# Data model: MG-710

- **Effect row** (dict): `effect` (name), `estimate`, `interval` [low, high], `level` (0.95), `method` (e.g.
  `percentile_bootstrap_ci`, `cluster_bootstrap_ci`, `newcombe_hybrid_score`, `newcombe_paired_score`,
  `clopper_pearson_exact`, `one_way_anova`, `bca_ci (sensitivity only)`), `n_units`, `n_clusters` (n_units when no
  cluster is declared), `zeros` (zero differences; 0 where not applicable), optional `resamples`, `seed`,
  `undefined`, `bias`, `acceleration`, `components` {between, within}, `reason` (nan estimate).
- **Units**: list of numbers (or (x, y) pairs for correlations).
- **Clusters**: list of non-empty unit lists; empty clusters are dropped and counted as 0 units.
