# Tasks: Run entry family D Python tests converted (MG-1083c2)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/harness-cli.md, quickstart.md
**Tests**: the feature is a test conversion; the converted CTests and the mutation runs are its tests.

## Phase 1: Setup

- [X] T001 Record the baseline of the three old tests (check counts 137, 95, 16; times) in specs/1083c2-mg-1083c2-run-entry-family-d-tests-converted/evidence/old-run.txt

## Phase 2: Foundational

- [X] T002 Move Env, PlantOpts, Planted and the helpers they use from tests/r6/runner/runner_harness.cpp into tests/harness/plant_root.h (namespace mgh::plant, inline, unchanged behaviour); runner_harness.cpp includes it
- [X] T003 Build through the build token and run `^governance\.r6_` runner cases plus `^evidence\.r7_runner_` through the test token (-j 4); log in evidence/plant-move.txt

## Phase 3: User Story 1 - run entry (P1)

- [X] T004 [US1] Write the assertion map of tests/r6/r7/run_entry_check.py (RE-nnn per check site) in evidence/run_entry_check.assertion-map.md
- [X] T005 [US1] Implement the shared pair machinery (old/new run, tree with the declared normalizations, tree diff, equiv verdict, git-state diagnostic, outcome line) and the run_entry case in tests/r6/r7/run_harness.cpp
- [X] T006 [US1] Register `r7_run_harness` with mg_r7_converted_test and switch evidence.r7_run_entry to `mg_core_tests r7_run_harness --case run_entry` in tests/evidence/CMakeLists.txt (properties unchanged)

## Phase 4: User Story 2 - rendering (P1)

- [X] T007 [US2] Assertion map of tests/r6/r7/run_rendering_check.py (RR-nnn) in evidence/run_rendering_check.assertion-map.md
- [X] T008 [US2] Implement the run_rendering case (cases table, raw tables, evidence-dir with the declared command, home and absolute-path scans, new-only exits, row O5 via one Python oracle call) in tests/r6/r7/run_harness.cpp
- [X] T009 [US2] Switch evidence.r7_run_rendering to the program in tests/evidence/CMakeLists.txt

## Phase 5: User Story 3 - runner context (P1)

- [X] T010 [US3] Assertion map of tests/r6/r7/test_runner_context.py (RC-nnn) in evidence/test_runner_context.assertion-map.md
- [X] T011 [US3] Implement the runner_context case in tests/r6/r7/run_harness.cpp and switch research.r7_runner_context in tests/r6/experiments.cmake

## Phase 6: Proof and removal

- [X] T012 Side by side: old and new on the real tree, logs evidence/old-run.txt and evidence/new-run.txt
- [X] T013 Mutation runner evidence/mutation-run.cmake (export copies with one literal of run_experiment.py changed) and log evidence/mutation-log.txt; every tree agrees; reachable ids caught, fixed-input ids named in the maps
- [X] T014 Delete tests/r6/r7/run_entry_check.py, run_rendering_check.py, test_runner_context.py; update run_routes_analysis.py docstring to name the new harness

## Phase 7: User Story 4 - census (P1)

- [X] T015 [US4] Update tests/governance/r8/python_census.tsv, family_d.tsv (run_routes_analysis.py kept as fixture), family_d_slices.tsv (MG-1083c2 removed, completion comment), mg965_reconciliation.tsv consumers
- [X] T016 [US4] Targeted tests through the test token (-j 4): the three tests, `^(governance|docs)\.`, `^evidence\.r7_`, the runner harness cases; log in evidence/targeted.txt; quickstart run record

## Dependencies

T001 → T002 → T003 → T005 → T006/T008/T011; T004, T007, T010 any time before T013; T012, T013 before T014; T014 before T015 → T016.

## Implementation strategy

US1 first (it holds the shared pair machinery the other two cases reuse), then US2 and US3, then the proof, removal and census.
