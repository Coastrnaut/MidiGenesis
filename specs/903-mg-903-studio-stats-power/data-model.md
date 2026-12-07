# Data model: `studio stats power` (MG-903)

## Params (closed schema)
| key | type | notes |
|---|---|---|
| entry | string | entry form (`--entry`); id forms E2, E-02, e02 |
| experiments | string | entry form only (`--experiments`); default docs/lab/round6/experiments-r6.md |
| units_text | string | units form |
| design | object | design form: `test` plus that test's arguments (below) |
| searches | boolean | entry/units forms, default true |
| reps | integer >= 1 | default 10000 (POWER_REPS) |
| seed | integer >= 0 | default 20261203 (POWER_SEED) |
| data | string | `--data FILE` merged after schema validation (MG-898 rule) |

Design tests and arguments (stats.py defaults):
- wilcoxon, sign: n (int >= 1), effect, alpha 0.05, search false
- mcnemar: n, p_b, p_c, alpha 0.05, alternative greater, search false
- tost: n, margin, effect 0.0, sd 1.0, alpha 0.05
- binomial_less: n, p1, p0, alpha 0.05
- binomial_mde: n (>= 0), p0, alpha 0.05, power 0.8
- wilson_halfwidth: n, p, z 1.959963984540054
- newcombe_halfwidth: n1, p1, n2, p2, z
- spearman_halfwidth: n, rho, level 0.95
- retrodesign: true_effect, se, alpha 0.05
- design_effect: cluster_size, icc 0.3
- effective_n: units, cluster_size 1, icc 0.3

## Result (schema mg.stats.power/1)
- `form`: "entry" | "units" | "design"
- entry/units: `sizing` (stats.py size_entry keys), `freeze_problem` (string or null), `entry` (entry form)
- design: `test`, `row` (the stats.py function output; for design_effect, effective_n, binomial_mde, wilson/newcombe/
  spearman halfwidth and power_binomial_less a bare number wrapped as {"value": x}), `n_for_power`, `mde` (null unless
  searched)
- `overrides`: {name: {registered, given}} for reps and seed

## Validation
- Exactly one of entry, units_text, design; searches only with entry/units; reps/seed apply to entry/units and
  simulated designs.
