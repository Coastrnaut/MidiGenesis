# Contract: power section of scripts/experiments/stats.py (MG-705)

## Command
`python -I scripts/experiments/stats.py <entry> [--root DIR] [--json]`
- entry: `E05`, `E-05` or `5`. Exit 0 with the sizing (text or JSON); exit 2 for an unknown entry or bad usage.

## Functions (all pure; random draws only through an explicit `random.Random`)
power_wilcoxon(n, effect, alpha=0.05, reps=10000, seed=20261203, rng=None) -> {power, mc_se, reps, prob_positive, ...}
power_sign(n, effect, alpha=0.05, reps=10000, seed=20261203, rng=None) -> same shape
power_mcnemar(n, p_b, p_c, alpha=0.05, alternative="greater") -> {power, ...}
wilson_halfwidth(n, p), newcombe_halfwidth(n1, p1, n2, p2), spearman_halfwidth(n, rho, level=0.95)
power_tost(n, margin, effect=0.0, sd=1.0, alpha=0.05) -> {power, ...}
retrodesign(true_effect, se, alpha=0.05) -> {power, type_s, type_m, ...}
design_effect(m, icc=0.3), effective_n(units, m=1, icc=0.3)
n_for_power(power_of_n, target=0.8, n_max=5000), mde(power_of_effect, target=0.8, lo=0, hi=5, tol=0.005)
size_entry(units_text) -> sizing; freeze_problem(sizing) -> str | None

## Freeze gate
`python -I scripts/experiments/freeze.py --write`: a new entry whose `freeze_problem` is not None → exit 7, message
`<Exx>: power ... < 0.8 ...: label the entry precision-only with a target half-width, or raise n`; nothing written.
