# Tasks: Native parity coverage for more stats methods (MG-1083j)

**Input**: specs/1083j-mg-1083j-stats-native-parity/ (spec.md, plan.md, research.md, data-model.md, contracts/)

## Phase 1: Setup

- [X] T001 Record the reading list (what was and was not read) in specs/1083j-mg-1083j-stats-native-parity/research.md R7 before writing goldens (already drafted; confirm unchanged at implement time)

## Phase 2: Foundational

- [X] T002 Hand-work goldens before code for the nine methods in tests/oracles/stats_methods/contract/goldens/{spearman,mann_whitney_auc,cliffs_delta,cluster_mean_t,cohen_kappa,mcnemar_odds_ratio,newcombe_unpaired_score,design_effect,effective_n}.json: at least one ordinary and one edge case each, `working` text, tolerance per field "declared before the first run" (exact counts, rel:1e-12 closed forms, rel:1e-10 Student-t p values, published:4 for the Student 1908 values)

## Phase 3: User Story 1 - Independent oracle methods (P1)

**Independent test**: oracle.stats_methods_contract lists 26 methods, passes every golden, rejects every planted golden, refuses every invalid case.

- [X] T003 [US1] Implement spearman, mann_whitney_auc, cliffs_delta, cluster_mean_t (with Student t tails by the regularized incomplete beta) and cohen_kappa in tests/oracles/stats_methods/association.h and association.cpp (standard C++20, no product header; null with a reason for undefined results)
- [X] T004 [P] [US1] Implement mcnemar_odds_ratio (Clopper-Pearson of b of b + c mapped by p/(1-p)), newcombe_unpaired_score (Newcombe 1998 method 10), design_effect (1 + (m - 1) icc, icc default 0.3) and effective_n (units / design effect, cluster_size default 1) in tests/oracles/stats_methods/effects.h and effects.cpp
- [X] T005 [US1] Add the nine methods and their argument readers (string lists for kappa; refusals: length mismatch, empty, negative, k > n, cluster_size < 1, icc outside [-1, 1]) to tests/oracles/stats_methods/main.cpp; register the sources and METHODS=26 in tests/oracles/stats_methods/Register.cmake
- [X] T006 [P] [US1] Add one planted golden per method in tests/oracles/stats_methods/contract/planted/ and refusal cases in tests/oracles/stats_methods/contract/invalid/; rewrite tests/oracles/stats_methods/contract/manifest.sha256 with MODE=write-manifest
- [X] T007 [US1] Update tests/oracles/stats_methods/PROTOCOL.md: nine method rows (algorithm, citation, R2 case), MG-1083j reading list, Not-in-the-oracle rows for spearman, aucMannWhitney, cliffsDelta, clusterMeanT, cohenKappa, mcnemarOddsRatio, riskDifference, designEffect, effectiveN, and contract/README.md tolerance classes (rel:1e-10 for Student t p values, published:4)
- [X] T008 [US1] Build Release through the token and run oracle.stats_methods_contract; fix only oracle code defects found against hand-worked goldens (no golden edit without a recorded reason)

## Phase 4: User Story 2 - Three-way parity rows (P1)

**Independent test**: governance.r6_stats_parity_native passes with the new rows and planted values caught; coverage check reports 17 covered.

- [X] T009 [US2] Add parity entries to tests/oracles/stats_methods/parity/cases.json: association entries for every MG-721 reference case of spearman, mann_whitney_auc, cluster_mean_t, cohen_kappa plus synthetic (Cliff, spearman row with interval, constant side, kappa one category, cluster_mean_t with mu); mcnemar_odds_ratio rows on paired proportion entries (interval as low/high fields, no c = 0 interval) and newcombe_unpaired_score rows on independent entries; a `power` group with design_effect and effective_n entries; one planted product value in the power group
- [X] T010 [US2] Add `power` to the evidence-log group list in tests/oracles/stats_methods/parity/ThreeWayParity.cmake
- [X] T011 [US2] Run governance.r6_stats_parity_native; record each disagreement in tests/oracles/stats_methods/parity/divergences.json (id, row, field, observed, proposed class, status pending) without changing tolerances, stats.py or the product
- [X] T012 [P] [US2] Update tests/governance/r8/stats_oracle_coverage.tsv rows auc_mann_whitney, cliffs_delta, spearman_row (estimate only), mcnemar_odds_ratio, risk_difference, design_effect, effective_n; run governance.r8_stats_oracle_coverage

## Phase 5: User Story 3 - Findings and remaining work (P2)

- [X] T013 [US3] Write specs/1083j-mg-1083j-stats-native-parity/evidence/findings.md: methods covered before/after, each finding (method, input, values, tolerance, proposed class), and every still-uncovered function with reason and hour estimate; copy the parity per-group logs

## Phase 6: Polish

- [X] T014 Run targeted tests through the token: oracle.stats_methods_contract, governance.r6_stats_parity_native, governance.r8_stats_oracle_coverage(_selftest), ^(governance|docs)\. ; record results (known failures of the brief only) in evidence/findings.md

## Dependencies

T001 -> T002 -> T003/T004 -> T005 -> T006 -> T008; T007 any time after T003; T009 after T005; T010 with T009; T011 after T008-T010; T012 after T009; T013 after T011; T014 last.

## Parallel opportunities

T003 and T004 (different files); T006 and T007; T012 beside T011.

## Implementation strategy

MVP: US1 for the three "oracle now" methods plus their parity rows; then the effect methods; the time box moves unreached methods to the remaining list (Clarifications).

## Results (2026-12-10)

- T008: oracle.stats_methods_contract driver run on the slot build: 26 goldens (122 cases), 25/25 planted rejected,
  32/32 refusals, tie defect and 4/4 mutations caught; every new golden passed on its first run.
- T011: governance.r6_stats_parity_native (test token, Python leg run on CPython 3.12.10): 170 rows, 425 values,
  0 disagreements, 4 known (PD-01, PD-02, unchanged), 0 stale, 10/10 planted caught; logs in evidence/parity-logs.
- T014: full Release build through the build token (2569 steps, exit 0); `^(governance|docs|oracle\.stats)\.`
  (407 tests) through the test token: failures r6_evidence_build_record, r8_dispositions, r8_spec_readers,
  r8_loc_census (known list of the brief) and governance.r6_pin_manifest (contract manifest count 69 -> 98: fixed by
  `cmake -DCLASS=pins -P cmake/goldens_update.cmake`, tests/fixtures/pins-manifest.json count 98). Rerun after the fix:
  r6_pin_manifest, r8_stats_oracle_coverage and its self-test 3/3 pass (a short direct ctest run, outside the token).

## Phase 7: Convergence

- [X] T015 Add a cliffs_delta refusal case (tests/oracles/stats_methods/contract/invalid/cliffs_delta_missing_low.json, field `low` missing), rewrite contract/manifest.sha256 and the pins-manifest count, rerun oracle.stats_methods_contract and governance.r6_pin_manifest per FR-002 (partial)

- T015 (2026-12-10): cliffs_delta refusal added; contract 26 goldens, 25/25 planted, 33/33 refusals; pins count 99; oracle.stats_methods_contract, governance.r6_pin_manifest, governance.r6_stats_parity_native, governance.r8_stats_oracle_coverage and its self-test 5/5 pass (test token).
