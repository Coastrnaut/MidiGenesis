# Contract additions to mg_oracle_stats_methods (MG-1048)

- Methods: `holm`, `bh_fdr`, `percentile_bootstrap_ci`, `cluster_bootstrap_ci`, `bca_ci`, `icc_oneway`; same `--in`, `--check`, output and
  exit codes as MG-1047's contract.
- Bootstrap options: `--indices <file>` (exact mode) or `--mc-seed <u64> --mc-stream <u64> --mc-resamples <n>`.
- Test-only: `--plant holm-step` (multiplier m - i), `--plant index-off-by-one` (indices read 1-based).
- Refusals (exit 5): empty family, p outside [0, 1], index out of range, wrong row length, malformed header, empty
  cluster, fewer than 2 ICC groups, N = k for ICC.
- `--list` prints 17 method ids after this feature.
