# Data model: MG-782

- **Pool**: `{id: "main-NN-a|b", song, sidecar, seeds[32], pass (plan-level, bool|null)}`.
- **Cell**: `{pool, ranker, status: observed|no_rank_command|excluded:<reason>|missing_output, top, top_pass,
  missing_objectives[]}`.
- **Result** (`result.json` via the runner): `outcome` (support|not_estimable|contrary), `reason`, `primary
  {metric, estimate (top-pick pass rate of the composite ranker), by_ranker {ranker: {top_pass, pools}},
  discordant_pools, n_pools, mde: "not_applicable: census of a frozen set"}`, `secondary {missingness_by_pool,
  kendall_by_pool, conflict_pools, composite_top3_nondominated {observed, random_expected}, exclusions}`, `coverage[]`.
