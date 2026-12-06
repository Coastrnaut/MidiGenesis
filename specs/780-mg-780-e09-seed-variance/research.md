# Research: E09 seed variance

- Decision: composite score from `studio lab rank --ranker composite` (MG-720, R6-010) per seed over a pool of the 24
  plans. Rationale: it is the shipped composite (MG-086 weighted mean of resolved objectives) reachable through the
  studio CLI, and one call per seed scores all 24 plans. Alternatives: recomputing a composite in Python from
  `metrics` values (rejected: a second definition of the composite, not the product's).
- Decision: per-metric values from `studio metrics --input <plan> --seeds S`. Rationale: one realisation per call,
  every registered metric, null for unknown (never 0). Alternative: `studio analyze seeds` (rejected: it uses seeds
  1..N, not the 20261203 family, and reports only mean and SD, not per-seed values).
- Decision: ICC(1) from stats.icc1 (one-way random effects, n0 for unbalanced groups, percentile bootstrap over whole
  briefs). Rationale: R6-127 ids icc_oneway and cluster_bootstrap_ci; already in stats.py on main (MG-721 is not on
  main; its validation does not gate a check entry).
- Decision: seeds 20261203 + k, k = 0..19. Rationale: the entry asks for the 20261203 family; contiguous offsets are
  the simplest declared list.
