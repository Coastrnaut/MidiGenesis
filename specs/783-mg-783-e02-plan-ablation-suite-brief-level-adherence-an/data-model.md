# Data Model: E02

- **Ablation record** (ablations.json `plans[]`): stratum (S1 | S2 | S3), unit, arm (full | flat | theme | register |
  looped), file (relative to out_dir), sha256, status (ablated | not_ablatable | uncompilable). Top level: analysis
  sha256, counts per arm and status.
- **Realisation row** (realisations.json): stratum, unit, arm, seed, status (scored | refused | excluded), bars,
  boundaries, labels, count_ok, order_ok, score (0, 0.5, 1; None for S1/S2), realised_key, key_met (True | False |
  None), tempo_pass, metre_pass.
- **Unit value**: per stratum, unit, arm: score_mean (S3), key_mean, metrics {id: value}.
- **Pair table** (pairs.json): stratum, ablation, n, units[], full[], ablated[], diffs[], wilcoxon row, HL row (S3).
- **Off-target row** (offtarget.json): stratum, ablation, field (key | metric id), family, n, raw TOST row; result
  carries estimate, interval90, equivalent, outcome only.
- **Red-team row** (redteam.json): case (RT-C15-1 | RT-C17-1), per metric or per brief values, statistic, interval,
  threshold, upheld, not_swappable count.
