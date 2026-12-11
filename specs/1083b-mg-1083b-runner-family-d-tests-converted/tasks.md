# Tasks: Runner family D Python tests converted (MG-1083b)

**Input**: specs/1083b-mg-1083b-runner-family-d-tests-converted/ (spec, plan, research, data-model, quickstart)
**Tests**: the feature is a test conversion; its proof is the old/new side-by-side and mutation logs (FR-004).

## Phase 1: Setup

- [X] T001 Record the old side: run governance.r6_deviation_planted, governance.r6_deviation_report and governance.r6_runner_refuses_unvalidated_method (Python) in the slot build through the test token; save the log to specs/1083b-mg-1083b-runner-family-d-tests-converted/evidence/old-run.txt

## Phase 2: Foundational

- [X] T002 Planted-root options in tests/r6/runner/runner_harness.cpp: PlantOpts gains an entries-text edit and a validated-methods text override (plant.py `P.FIX` copy and `P.write(validated_methods.json, real)` of the old refusal test); an `mg_evidence` path helper beside the studio core

## Phase 3: User Story 1 - Deviation report tests (P1)

- [X] T003 [US1] Case deviation_planted in tests/r6/runner/runner_harness.cpp: per fixture of tests/r6/runner/planted_deviations a run folder (manifest.json, result.json, attempts.jsonl) and a planted git root (scripts/experiments/eNN/declared.json committed at `analysis_committed_utc`); `mg_evidence deviations`; classes and severities equal the fixture `expect`, counts per severity, registry statement, union D1..D10 and X1..X6 (DP-001..DP-005)
- [X] T004 [US1] Case deviation_report in tests/r6/runner/runner_harness.cpp: planted call-log analysis (stats lines `["spearman","percentile_bootstrap_ci",...]`, rho 0.8), E94 clean run, E90 run, D1 declaration, hand notes kept and deleted finding restored, append without markers, missing files named, round summary, exit codes 2/2/3, runner source has no network client (DR-001..)
- [X] T005 [US1] Assertion map specs/1083b-mg-1083b-runner-family-d-tests-converted/evidence/test_deviation.assertion-map.md (old line, old check, new id, subject old -> new, expected source)

## Phase 4: User Story 2 - Unvalidated-method refusal test (P1)

- [X] T006 [US2] Case unvalidated_method in tests/r6/runner/runner_harness.cpp: hand-written 20 validated ids equal validated_methods.json and `studio stats describe --json`; nested cluster resample in hodges_lehmann, bca_ci, rank_biserial_row recorded once with 5 clusters (planted minimum 5, check step `1 cluster bootstrap(s), smallest 5 >= 5`); E92 naming bca_ci refused (exit 7, `method_not_validated: bca_ci`, no primary); k-1 clusters refused with the reason and deviations.md line, k clusters pass with support; `--evidence FILE` writes {test, failures, runs} (UM-001..)
- [X] T007 [US2] Assertion map specs/1083b-mg-1083b-runner-family-d-tests-converted/evidence/test_unvalidated_method.assertion-map.md

## Phase 5: Registration and proof

- [X] T008 Re-register the three tests in tests/governance/CMakeLists.txt as `mg_core_tests r6_runner_harness <case>` with the same names, labels, timeouts and pass regexes; NAME pattern of the r6_runner_harness mg_r7_converted_test call gains deviation_* and FIXTURES gains planted_deviations; drop the two deviation tests from MG963_ORACLE_RUNNER_TESTS (no oracle export needed)
- [X] T009 Build through the build token; run the three new tests (new-run.txt); run each mutation of evidence/mutation-cases.txt on a copy of the case (mutation-log.txt: every assertion id caught)

## Phase 6: User Story 3 - Census and map (P1)

- [X] T010 [US3] Delete tests/r6/runner/test_deviation.py and tests/r6/runner/test_unvalidated_method.py
- [X] T011 [US3] tests/governance/r8/python_census.tsv: drop the two rows; test_stats_parity.py and tests/r6/stats/r7/make_pins.py -> `exception stats-oracle`; tests/r6/runner/fixtures/analyses/{_common,e90..e97}.py -> `pending MG-1085`
- [X] T012 [US3] tests/governance/r8/family_d.tsv: drop the rows of the files above; oracle_runner.py -> MG-1083c; tests/governance/r8/family_d_slices.tsv: drop MG-1083b with a completion comment; tests/governance/r8/mg965_reconciliation.tsv consumers equal the tree
- [X] T013 [US3] Targeted tests: governance.r8_python_census(_selftest), `^(governance|docs)\.` and the runner area (governance.r6_runner*, governance.r6_claim_table_rules_frozen, evidence.r7_runner_failure_standins) through the test token; log in evidence/targeted.txt

## Dependencies

T001 before T010. T002 before T003/T004/T006. T008 before T009. T009 before T010. T010 before T011..T013.

## Parallel opportunities

T005 and T007 (maps) can be written beside T003/T004/T006 (different files).

## Implementation strategy

US1 and US2 cases first (old Python still present), prove, then delete and update the census (US3).

## Phase 7: Convergence

- [X] T014 Align FR-004 in specs/1083b-mg-1083b-runner-family-d-tests-converted/spec.md with SC-003: the tool-constant ids DP-003, DR-003, DR-005 and UM-002 are named in the assertion maps instead of being caught by an input mutation per FR-004 (contradicts)
- [X] T015 Reword the oracle_runner.py reason in tests/governance/r8/family_d.tsv so no family D row names MG-1083b per SC-004 (partial)
