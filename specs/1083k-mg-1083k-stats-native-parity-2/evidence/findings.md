# MG-1083k findings and remaining work (for research)

## Coverage

| Measure | Before (MG-1083j) | After (MG-1083k) |
|---|---|---|
| stats.py functions called by tests/r6/stats covered by the native parity (governance.r8_stats_oracle_coverage) | 17 of 64 | 23 of 64 |
| Oracle methods (`mg_oracle_stats_methods --list`, oracle.stats_methods_contract) | 26 | 32 |
| Contract cases / planted / refusals | 122 / 25 / 33 | 147 / 31 / 42 |
| Native parity product calls / rows / values (governance.r6_stats_parity_native) | 103 / 170 / 425 | 135 / 202 / 487 |
| Planted product values caught | 10/10 | 14/14 |
| Known divergences | 4 (PD-01, PD-02) | 5 (PD-01, PD-02 unchanged; PD-03 new) |

Newly covered (coverage record): permutation_test (permutation_test_exact, exact branch only), power_mcnemar
(power_mcnemar), known_groups (known_groups_estimate, estimate only), wilson_halfwidth, newcombe_halfwidth,
spearman_halfwidth (same names).

Run of record for this branch: governance.r6_stats_parity_native on the slot build (oracle rebuilt from this branch,
product unchanged), Python leg run (CPython 3.12.10): 202 rows, 487 values, 0 disagreements, 5 known divergences,
0 stale, 0 planted missed; logs in `parity-logs/`. Contract: 32 goldens (147 cases), 31/31 planted rejected, 4/4
mutations caught, 42/42 refusals. Every new golden passed on its first run within the tolerance declared before it
(no tolerance, golden or case changed after a run).

## Findings

- F1 / PD-03 (spec ambiguity, new divergence entry): `spearman_halfwidth` at n = 25, rho = -1, level 0.9 (the
  test_stats_parity power design with rho -1): product and stats.py give 9.686012978349368e-07, the oracle null. With
  the Bonett and Wright 2000 Fisher z interval the half-width is undefined at |rho| = 1 (atanh is infinite). The finite
  value suggests rho is moved just inside (-1, 1) before the transform, a convention stated in neither MG-903 nor
  MG-721. Alternatives for research to rule: undefined (null, the oracle), 0 (a degenerate interval), or the clamp (its
  constant stated in a spec). No sizing decision changes at this value. Recorded in `parity/divergences.json`; no
  tolerance or case changed. At n = 3 all three legs agree on null.
- Agreement notes (no action): the permutation exact branch agrees exactly on every row, including the MG-721
  `exact_branch` case whose floating sums tie in exact arithmetic (0.5 + 1.2 against 1.7) and an explicit tie case, so
  the product also counts floating ties as at least as extreme. McNemar power agrees to about 2e-15 relative on all
  eight designs (the three MG-903 power_reference cases included). Known groups pool all songs' values (a song with one
  empty side contributes its other side) on all three legs.
- Observation: the product refuses n = 0 in the half-width designs (`studio.usage.params`); the oracle refuses n < 1
  too; consistent, no row.

## Remaining uncovered functions (41), reason and estimate

Estimates are agent hours for an oracle method, goldens, plants, refusals and parity rows on the pattern of this
feature.

| Function(s) | Reason not covered | Estimate |
|---|---|---|
| tost_paired, tost_proportions, tost_paired_proportions, tost_correlation, equivalence_outcome | research ruling "oracle before first primary use"; definitions (margins, which interval, the equivalence label) need a spec decision from the contracts | 3-4 h together |
| kendall_row | research ruling "no oracle" for Kendall tau-b | - (ruling) |
| hodges_lehmann_two_sample, rank_biserial_row, bootstrap_rank_biserial | no `studio stats` call returns them today (product command needed before a three-way row) | 2 h after a product surface exists |
| spearman_bootstrap_ci, effective_number_ci, bca_ci | bootstrap intervals: no product index export (research R10) | - (needs export) |
| correlation_matrix, jacobi_eigenvalues, average_linkage, clusters_at, effective_number, mtmm, song_means, matrix_table, levels_rows, monotonicity | metric-structure analyses, no primary claim (PROTOCOL.md); deterministic, coverable with the existing spearman | 4-6 h |
| retrodesign, _wilcoxon_critical | sizing helpers; retrodesign (Gelman and Carlin 2014) is a closed form plus a Monte Carlo exaggeration ratio; the critical value is exact and coverable | 1.5 h (critical value and the closed-form part) |
| power_wilcoxon, power_sign, power_tost, size_entry | Monte Carlo power on the product's stream (no exported draws) and the units-text parser | ruling |
| adjust_families | registry plumbing around holm/bh (both covered) | 1 h |
| analyse_specification, enumerate_specifications, sample_specifications, validate_multiverse, robustness_label, main | multiverse tooling and the module entry point, not statistics methods | - (tooling) |
| check_reference, coverage, min_validated_clusters, sim_cells, sim_replication, validated_methods | validation and simulation tooling of the oracle itself | - (tooling) |

The sampled branch of permutation_test (above 16 non-zero differences) and the known-groups bootstrap interval stay
uncovered inside their now-covered rows (research R10, no exported draws).

## Targeted tests

See tasks.md T015 (results recorded there after the run).
