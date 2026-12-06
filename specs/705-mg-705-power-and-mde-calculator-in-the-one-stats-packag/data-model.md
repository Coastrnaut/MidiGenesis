# Data model: MG-705

## Sizing (`size_entry` result; `stats.py E-NN --json`)
kind (census | precision-only | wilcoxon_signed_rank | sign | mcnemar_exact | not_sized), text, target_power (0.8),
n, alpha, effect, prob_positive, power, mc_se, reps, seed, search_reps, n_for_power (int or null), mde (float or null),
cluster_size, icc, effective_n (when m > 1), half_width (precision-only), p_b, p_c (McNemar), problem (not_sized
reason), entry, freeze_problem (string or null).

## Reference table (`midigenesis.r6.power_reference.v1`)
seed (20261204), reps (10000), cases[]: {kind, inputs..., power | value | type_s/type_m, mc_se (simulated),
critical (Wilcoxon), tolerance (optional), source}.

## Self-test evidence (`midigenesis.r6.power_selftest.v1`)
reference[] {kind, case, computed}, entries {sized, underpowered, precision-only}, failures[].
