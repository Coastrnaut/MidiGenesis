# Tasks: Reproduce and release family D Python tests converted (MG-1083c3)

**Input**: specs/1083c3-mg-1083c3-reproduce-release-family-d-tests-converted/ (spec.md, plan.md, research.md,
data-model.md, contracts/harness-cli.md, quickstart.md)

## Phase 1: Setup

- [ ] T001 Record the old baseline: run evidence.r7_reproduce, evidence.r7_reproduce_tracks and evidence.r7_release (old Python) through the test token; check counts and verdicts in specs/1083c3-mg-1083c3-reproduce-release-family-d-tests-converted/evidence/old-run.txt

## Phase 2: Foundational

- [ ] T002 Add the program skeleton (options, oracle launcher lookup through `python -I tests/r6/runner/oracle_evidence.py`, oracle runner `python -I <launcher> <args> --root`, evidence runner with the bytecode drop, report with `FAIL <id>` lines and `<name>: OK (<n> checks)`) in tests/r6/r7/repro_harness.cpp
- [ ] T003 Register `mg_r7_converted_test(NAME evidence.r7_repro_* PROGRAM r7_repro_harness ...)` beside r6_reproduce in tests/r6/experiments.cmake (CRLF preserved)
- [ ] T004 Add the committed-root setup through the oracle (clean run-all, results copied, table spec, inventory, claims holm/table, tables render, commit; release adds the planted manuscript) in tests/r6/r7/repro_harness.cpp

## Phase 3: User Story 1 - reproduce (P1)

**Independent test**: evidence.r7_reproduce passes on the real tree; an oracle mutant fails both sides.

- [ ] T005 [US1] Port the reproduce case (both(), norm(), declared(), timing_listed(), the guard, environment, value, table line, failures, planted verdict) with ids RP-nnn in tests/r6/r7/repro_harness.cpp
- [ ] T006 [P] [US1] Write the assertion map for reproduce_check.py main() and the test_reproduce.py helpers it calls in specs/1083c3-mg-1083c3-reproduce-release-family-d-tests-converted/evidence/reproduce_check.assertion-map.md

## Phase 4: User Story 2 - tracks (P1)

**Independent test**: evidence.r7_reproduce_tracks passes on the real tree; paired expected-value mutants fail both.

- [ ] T007 [US2] Port tracks_main (clean A/B/C, six cases, refusals, cause-file rules, planted verdict) with ids RT-nnn in tests/r6/r7/repro_harness.cpp
- [ ] T008 [P] [US2] Append the tracks section to the reproduce assertion map

## Phase 5: User Story 3 - release (P1)

**Independent test**: evidence.r7_release passes on the real tree; an oracle mutant fails both.

- [ ] T009 [US3] Port release_check.py (assemble --run, --dev-bin view, taken stamp, assemble failures, check cases, refs, planted verdict) with ids RL-nnn in tests/r6/r7/repro_harness.cpp
- [ ] T010 [P] [US3] Write the assertion map for release_check.py and the test_release.py helpers it calls in specs/1083c3-mg-1083c3-reproduce-release-family-d-tests-converted/evidence/release_check.assertion-map.md

## Phase 6: Proof and switch

- [ ] T011 Build through the build token; run the new program for the three cases beside the old tests; counts in specs/1083c3-mg-1083c3-reproduce-release-family-d-tests-converted/evidence/new-run.txt equal old-run.txt
- [ ] T012 Write the mutation runner evidence/mutation-run.cmake (oracle evidence.py mutants, MG_R7_ORACLE_RUNNER per copy, old and new per test) and run it; log in evidence/mutation-log.txt, every line agree
- [ ] T013 Run the three paired expected-value mutants for the tracks labels (scratch copy of reproduce_check.py; in-tree repro_harness.cpp edit, rebuild, run, restore); log in evidence/mutation-log-tracks.txt; record reach per id in the maps
- [ ] T014 Switch the three add_test commands to `mg_core_tests r7_repro_harness --case ...` with unchanged properties in tests/evidence/CMakeLists.txt

## Phase 7: User Story 4 - census and removal (P1)

- [ ] T015 [US4] Delete tests/r6/r7/reproduce_check.py, tests/r6/r7/release_check.py, tests/r6/pipeline/reproduce/test_reproduce.py and tests/r6/release/test_release.py
- [ ] T016 [US4] Update tests/governance/r8/python_census.tsv, family_d.tsv (rows dropped; pipeline_plant.py and oracle_evidence.py reasons no longer name removed importers), family_d_slices.tsv (row removed, completion comment), mg965_reconciliation.tsv (consumers equal the tree) and tests/r6/end_user_paths/honesty-reasons.json; census, no-python-tooling and honesty tests pass

## Phase 8: Polish

- [ ] T017 Targeted tests through the test token (-j 4, --timeout 900): the three tests, `^(governance|docs)\.`, `^evidence\.r7_`, governance.r6_reproduce_* and governance.r6_release_*; log in evidence/targeted.txt; quickstart run record

## Dependencies

T001 → T002 → T003/T004 → T005, T007, T009 (same file, sequential) → T011 → T012, T013 → T014 → T015 → T016 → T017.
T006, T008, T010 any time before T012.

## Implementation strategy

MVP: US1 (reproduce) first, then tracks and release in the same program; no Python is removed before T012 and T013
agree.
