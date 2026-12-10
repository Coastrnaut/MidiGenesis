# MG-1083j findings and remaining work (for research)

## Coverage

| Measure | Before (MG-1083e) | After (MG-1083j) |
|---|---|---|
| stats.py functions called by tests/r6/stats covered by the native parity (governance.r8_stats_oracle_coverage) | 10 of 64 | 17 of 64 |
| Oracle methods (`mg_oracle_stats_methods --list`, oracle.stats_methods_contract) | 17 | 26 |
| Native parity rows / values (governance.r6_stats_parity_native) | 116 / 267 (MG-1048 cases) | 170 / 425 |
| Planted product values caught | 5/5 | 10/10 |

Newly covered (coverage record): auc_mann_whitney (mann_whitney_auc), cliffs_delta (cliffs_delta), spearman_row
(spearman, estimate only), mcnemar_odds_ratio (mcnemar_odds_ratio), risk_difference (newcombe_unpaired_score),
design_effect, effective_n. Also covered in the parity run and PROTOCOL.md but not called by the slice-e tests:
cluster_mean_t (research "oracle now") and cohen_kappa (research "before first primary use").

Run of record for this branch: governance.r6_stats_parity_native on the slot build of 3f3220b45 (Python leg run,
CPython 3.12.10): 170 rows, 425 values, 0 disagreements, 4 known divergences (PD-01, PD-02, unchanged from MG-1048),
0 stale, 0 planted missed; logs in `parity-logs/`. Contract: 26 goldens (122 cases), 25/25 planted rejected, 33/33
refusals (33 after T015 added the cliffs_delta refusal); every new golden passed on its first run within the tolerance declared before it (no tolerance or golden
changed after a run).

## Findings

No new disagreement between the product, stats.py and the oracle: no divergences.json entry is added. Two items for
research:

- F1 (MG-721 reference precision, cluster_mean_t): the reference file `tests/r6/stats/reference/cluster_mean_t.json`,
  case `clusters_0` (clusters [[0.2, 0.5, 0.1], [0.9, 1.4], [0.3, 0.6, 0.8, 0.2], [1.1, 0.7]], mu 0, df 3), gives
  p_greater 0.01993562117733318 and p_two_sided 0.03987124235466636. The exact df = 3 closed form (A and S 26.7.3,
  60 digits) gives 0.019935621184917242 and 0.039871242369834484 (relative difference 3.8e-10). Product, stats.py and
  oracle agree with the exact value to within 1e-15 relative (parity row `cluster_mean_t/clusters_0`, tolerance
  rel:1e-10). Case `clusters_1` (df 4) differs by 3e-12 relative. The reference file's tolerance class is "closed"; the
  generator's t distribution appears to be approximate at about 1e-10. Proposed class: reference-data precision (no
  product or stats.py defect); research to rule whether the reference value or its tolerance is restated (no file
  changed here).
- F2 (parity driver, fixed in this branch): a planted product value whose path names a fixed array index (for example
  `risk_difference/interval/0`) matched no row, because the driver only looked for the `*` form of the path, and it was
  skipped without a message. ThreeWayParity.cmake now accepts the literal path as well and fails when a plant reaches
  no row (checked on a scratch copy with a planted path `row/nothing`: the run failed naming it). Existing plants are
  unaffected (all 5 MG-1048 plants still caught).

Observations (no action): the product's `odds_ratio` block omits `b` and `c` when b = c = 0; the oracle refuses
unequal x/y lengths for Spearman while the product uses the shorter length (`spearman-lengths` in test_stats_parity),
so those inputs are not in the native rows.

## Remaining uncovered functions (47), reason and estimate

Estimates are agent hours for an oracle method, goldens, plants, refusals and parity rows on the pattern of this
feature.

| Function(s) | Reason not covered | Estimate |
|---|---|---|
| tost_paired, tost_proportions, tost_paired_proportions, tost_correlation, equivalence_outcome | research ruling "oracle before first primary use"; definitions (margins, which interval, the equivalence label) need a spec decision from the contracts | 3-4 h together |
| permutation_test | seeded Monte Carlo above the exact limit; exact enumeration below it is coverable (exact part ~1.5 h); the sampled part needs exported draws (research R10) | 1.5 h (exact part) |
| kendall_row | research ruling "no oracle" for Kendall tau-b | - (ruling) |
| hodges_lehmann_two_sample, rank_biserial_row, bootstrap_rank_biserial | no `studio stats` call returns them today (product command needed before a three-way row); estimates oracle-coverable | 2 h after a product surface exists |
| spearman_bootstrap_ci, known_groups, effective_number_ci, bca_ci | bootstrap intervals: no product index export (research R10); estimates of known_groups (pooled AUC) coverable by the new methods | 1 h (known_groups estimate) |
| correlation_matrix, jacobi_eigenvalues, average_linkage, clusters_at, effective_number, mtmm, song_means, matrix_table, levels_rows, monotonicity | metric-structure analyses, no primary claim (PROTOCOL.md); deterministic, coverable with the new spearman | 4-6 h |
| wilson_halfwidth, newcombe_halfwidth, spearman_halfwidth, retrodesign, _wilcoxon_critical | sizing helpers; formulas are planning conventions to be stated in a spec first | 2-3 h |
| power_wilcoxon, power_sign, power_tost, power_mcnemar, size_entry | Monte Carlo power on the product's stream (power_mcnemar is exact and coverable, ~1 h) | 1 h (mcnemar) + ruling for the rest |
| adjust_families | registry plumbing around holm/bh (both covered) | 1 h |
| analyse_specification, enumerate_specifications, sample_specifications, validate_multiverse, robustness_label, main | multiverse tooling and the module entry point, not statistics methods | - (tooling) |
| check_reference, coverage, min_validated_clusters, sim_cells, sim_replication, validated_methods | validation and simulation tooling of the oracle itself | - (tooling) |

## Targeted tests

See tasks.md T014 (results recorded there after the run).
