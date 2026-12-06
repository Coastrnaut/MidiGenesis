# Tasks: Effect sizes with cluster bootstrap, BCa and Newcombe intervals (MG-710)

**Input**: specs/710-mg-710-effect-sizes-with-cluster-bootstrap-bca-and-newc/
**Tests**: requested (governance.r6_stats_effects; governance.r6_stats_parity and governance.r6_stats_power stay green)

## Phase 1: Setup

- [X] T001 Register governance.r6_stats_effects in tests/governance/CMakeLists.txt (python -I tests/r6/stats/test_effects.py --evidence .autonomy/evidence/MG-710/effects-selftest.json, PASS_REGULAR_EXPRESSION "r6_stats_effects: OK", TIMEOUT 600)
- [X] T002 [P] Write tests/r6/stats/effects_reference.json with the published values only and their locators (Newcombe 1998 Stat Med 17:873-890 Table II method 10, four examples, four decimals; Shrout and Fleiss 1979 ICC(1,1) = .17 on their six-target table)

## Phase 2: Foundational

- [X] T003 Add `_draw(rng, items)` to scripts/experiments/stats.py and route `bootstrap_ci`, `bootstrap_rank_biserial`, `spearman_bootstrap_ci` through it with the same draw order (bit-identical); add `effect_row(...)` with the eight fields (effect, estimate, interval, level, method, n_units, n_clusters, zeros)
- [X] T004 Add `percentile_bootstrap_ci(units, stat)` and `cluster_bootstrap_ci(clusters, stat)` (clusters with replacement, then units inside each drawn cluster, statistic on the flattened units; `_draw` takes no random number for a one-item list so one unit per cluster equals the case-level interval; quantile7; defaults 10,000 resamples, seed 20261203, level 0.95, two-sided equal tails) to scripts/experiments/stats.py

## Phase 3: User Story 1 - effect rows (P1)

- [X] T005 [US1] Add `hodges_lehmann(diffs)`, `hodges_lehmann_two_sample(x, y)` (each sample resampled on its own) and `rank_biserial_row(diffs, clusters=None)` (zeros = count of zero differences) to scripts/experiments/stats.py
- [X] T006 [US1] Add `risk_difference(k1, n1, k2, n2)` (Newcombe hybrid score) and `paired_risk_difference(a, b, c, d)` (Newcombe paired method 10, plain phi, phi = 0 for a zero denominator) to scripts/experiments/stats.py
- [X] T007 [US1] Add `clopper_pearson(k, n, level)` and `mcnemar_odds_ratio(b, c)` (c = 0 -> inf upper, b = 0 -> 0, b = c = 0 -> nan with reason) to scripts/experiments/stats.py
- [X] T008 [US1] Add `spearman_row`, `kendall_row` (undefined resamples dropped and counted) and `icc1(groups)` (one-way ANOVA, n0 for unbalanced groups, negative kept, components between/within, nan with reason below 2 groups or without replicates) to scripts/experiments/stats.py
- [X] T009 [US1] Test part in tests/r6/stats/test_effects.py: published values, brute-force hand computations for every effect, eight fields on every row, zeros beside every rank-biserial, edge cases (no units, all zeros, McNemar zero cells, constant side, ICC limits)

## Phase 4: User Story 2 - clustered intervals (P1)

- [X] T010 [US2] Test in tests/r6/stats/test_effects.py: planted 8 clusters x 10 identical cases gives a strictly wider clustered interval than the case-level one (n units 80, n clusters 8); one unit per cluster equals the case-level interval for the same seed

## Phase 5: User Story 3 - sensitivity only (P2)

- [X] T011 [US3] Add `bca_ci(units, stat, clusters=None)` (bias correction and jackknife acceleration, method `bca_ci (sensitivity only)`) to scripts/experiments/stats.py; test that no entry of docs/lab/round6/experiments-r6.md names `bca_ci` or a Newcombe id in its methods

## Phase 6: Polish

- [X] T012 Document the effect section in scripts/experiments/README.md; run governance.r6_stats_effects, governance.r6_stats_parity, governance.r6_stats_power and governance.r6_multiplicity_*

## Dependencies

T003 -> T004 -> T005..T008 -> T009/T010; T011 after T004; T001/T002 any time. MVP: Phases 1-3.
