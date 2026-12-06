# Contract: E02 result.json (validated by run_experiment.validate)

- `outcome`: support | null | contrary | not_estimable; `reason` for contrary and not_estimable; `coverage` (non-empty)
  for not_estimable.
- `primary`: {metric, stratum "S3", estimate (Hodges-Lehmann shift full - flat), interval [lo, hi] (percentile
  bootstrap 95%), p_raw (one-sided exact Wilcoxon, or sign test under the runner's fallback), method, mean_difference,
  n_units, zeros, mde (number, d units), mde_preregistered {family 0.55, round 0.83}}. Exactly one p-named key.
- `secondaries`: list of {id "E02.theme" | "E02.register", estimate, interval, p_raw, n_units, step_down_rejected}.
- `secondary`: {offtarget: {S3|S1|S2: {flat|theme|register: [{field, family, n, estimate, interval90, equivalent,
  outcome}]}}, checks: {manipulation, tempo_metre}, strata: {S1, S2: {status, n, coverage?}}, redteam: {RT-C15-1,
  RT-C17-1}, ablation_counts}. No p-named key, no key matching holm/adjust/fdr/q_value.
