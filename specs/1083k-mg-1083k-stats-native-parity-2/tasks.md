# Tasks: Native parity coverage, second slice (MG-1083k)

**Input**: Design documents from `specs/1083k-mg-1083k-stats-native-parity-2/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/oracle-methods.md

Tests are the feature itself (oracle contract cases and parity rows); goldens are written before the oracle code.
All paths below are under `tests/oracles/stats_methods/` unless given in full. Builds and ctest only through the
build/test tokens from the slot root.

## Phase 1: Setup

- [X] T001 Record the MG-1083k reading list and "not read" list in tests/oracles/stats_methods/PROTOCOL.md header (sources: Fisher 1935, Good 2005, Miettinen 1968, Agresti 2013 §11.1, Wilson 1927, Newcombe 1998, Bonett and Wright 2000; repository files per research.md R7) before any oracle code

## Phase 2: Foundational

- [X] T002 Declare the tolerances of every new field (data-model.md) in the golden files before the first run: write contract/goldens/permutation_test_exact.json, power_mcnemar.json, known_groups_estimate.json, wilson_halfwidth.json, newcombe_halfwidth.json, spearman_halfwidth.json with hand-worked cases (ordinary and edge per method, working shown: exact counts for permutation and McNemar power, closed forms at 30+ digits for the half-widths)

## Phase 3: User Story 1 - Independent oracle methods (P1)

**Goal**: six oracle methods with goldens, plants and refusals. **Independent test**: oracle.stats_methods_contract with METHODS=32.

- [X] T003 [US1] Implement permutation_test_exact and power_mcnemar in tests/oracles/stats_methods/permutation.h/.cpp ("more than 20 non-zero" refused; "p_b + p_c > 1" refused; alternative default greater, alpha default 0.05)
- [X] T004 [P] [US1] Implement wilson_halfwidth, newcombe_halfwidth, spearman_halfwidth and known_groups_estimate in tests/oracles/stats_methods/sizing.h/.cpp (null with a reason at n <= 3 or abs(rho) = 1; empty pooled group null)
- [X] T005 [US1] Register the methods and argument readers (songs) in tests/oracles/stats_methods/main.cpp and the sources plus METHODS=32 in tests/oracles/stats_methods/Register.cmake
- [X] T006 [US1] Add one planted golden per method under contract/planted/ and at least one refusal per method under contract/invalid/; rewrite contract/manifest.sha256 with StatsMethodsContract.cmake MODE=write-manifest; update contract/README.md
- [X] T007 [US1] Build Release through the build token and run oracle.stats_methods_contract through the test token; record the result here (no tolerance or golden changed after a run). Result: oracle.stats_methods_contract Passed through the test token: 32 goldens (147 cases), 31/31 planted rejected, 4/4 mutations caught, 42/42 refusals; each new golden passed on its first run (direct --check before the ctest run)
- [X] T008 [US1] Add the six method rows and update the "Not in the oracle" rows of permutationTest, powerMcnemar, knownGroups, wilsonHalfwidth, newcombeHalfwidth, spearmanHalfwidth in tests/oracles/stats_methods/PROTOCOL.md

## Phase 4: User Story 2 - Three-way parity rows (P1)

**Goal**: parity rows and plants. **Independent test**: governance.r6_stats_parity_native OK, governance.r8_stats_oracle_coverage 23 covered.

- [X] T009 [US2] Add paired permutation entries (MG-721 exact_branch, ties, all zeros, 16 non-zero, negative-dominated), power entries (McNemar designs of test_stats_parity plus a default-greater case; half-width designs plus edge cases incl. spearman abs(rho) = 1 and n = 3) and association known-groups songs entries to tests/oracles/stats_methods/parity/cases.json, paths per contracts/oracle-methods.md
- [X] T010 [US2] Add planted product values (paired permutation p, power McNemar power, power half-width, association known-groups AUC) to parity/cases.json "planted"; update parity/ThreeWayParity.cmake messages (permutation_test exact branch covered) and the note in cases.json
- [X] T011 [US2] Run governance.r6_stats_parity_native through the test token with evidence logs into specs/1083k-mg-1083k-stats-native-parity-2/evidence/parity-logs/; record every disagreement in parity/divergences.json (PD-03 onward) without touching PD-01/PD-02. Result: first run 202 rows, 487 values, 1 disagreement (spearman_halfwidth/rho_minus_one, oracle null, product and stats.py 9.686e-07) recorded as PD-03 (spec ambiguity) with no tolerance or case change; rerun OK: 0 disagreements, 5 known divergences, 0 stale, 0 planted missed (14 plants, 4 new), Python leg run (CPython 3.12.10)
- [X] T012 [US2] Update tests/governance/r8/stats_oracle_coverage.tsv rows permutation_test, power_mcnemar, known_groups, wilson_halfwidth, newcombe_halfwidth, spearman_halfwidth (header note MG-1083k, 23 of 64) and run governance.r8_stats_oracle_coverage and its selftest

## Phase 5: User Story 3 - Findings and remaining work (P2)

- [X] T013 [US3] Write specs/1083k-mg-1083k-stats-native-parity-2/evidence/findings.md: coverage before/after, run of record, findings with proposed classes, remaining uncovered functions with reason and estimate

## Phase 6: Polish

- [X] T014 If pin/manifest counts changed, regenerate the pins manifest through goldens_update CLASS=pins and run its test. Result: stats_methods contract count 99 -> 120 regenerated with CLASS=pins; CHECK_PINS OK (1372 files)
- [X] T015 Merge origin/round8/mg-1083j-stats-parity state check (branch base), then targeted tests through the test token: oracle.stats_methods_contract, governance.r6_stats_parity_native, governance.r8_stats_oracle_coverage*, oracle.stats_bootstrap_mc, ^(governance|docs)\.; record results here. Result (branch contains the MG-1083j tip 3ee5ad548): ^(governance|docs)\. 403/407 passed, the 4 failures all in the brief's known list (r6_evidence_build_record, r8_dispositions, r8_spec_readers, r8_loc_census); governance.r6_stats_parity_native and governance.r8_stats_oracle_coverage(+_selftest) passed within it; ^oracle\.stats 2/2 passed (stats_methods_contract, stats_bootstrap_mc)

## Dependencies

T001 -> T002 -> T003/T004 -> T005 -> T006 -> T007 -> T008; T009..T012 after T007; T013 after T011/T012; T014, T015 last.
Parallel: T003 and T004 (different files).

## Implementation strategy

MVP is US1 (permutation exact part first, in spec order); then parity rows; then findings.
