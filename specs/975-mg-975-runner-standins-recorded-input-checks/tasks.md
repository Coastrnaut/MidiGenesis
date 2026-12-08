# Tasks: Runner failure stand-ins, recorded-input no-peek checks and the fixture regeneration test (MG-975)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/tests.md, quickstart.md

## Phase 1: Setup

- [x] T001 Register the four tests and the stand-in target in tests/r6/runner/r7_runner_checks.cmake (contracts/tests.md; T1 declarations through mg_r7_converted_test) and include it from tests/governance/CMakeLists.txt

## Phase 2: User Story 1 - failure stand-ins (P1)

- [x] T002 [US1] Stand-in program (crash, hang, startfail by MG_STUDIO_STANDIN) in tests/r6/runner/studio_failure_standin.cpp
- [x] T003 [US1] Case failure_standins (FS-001..005, planted E93 analysis with a 5 s call timeout, hand-written records) in tests/r6/runner/runner_harness.cpp

## Phase 3: User Story 2 - no-peek (P1)

- [x] T004 [US2] List reading with floors 72/74/22, git ls-files and scan roots, match classes and allow-list rules in tests/r6/runner/recorded_inputs_no_peek.cpp
- [x] T005 [US2] Self-tests NP-001..015 (planted sealed, recorded, fixture copies; allow-listed copies; fail-closed cases; certificate mode with a holdout stand-in folder) in tests/r6/runner/recorded_inputs_no_peek.cpp
- [x] T006 [US2] Refusal cases NP-012/013 against mg_evidence (exit 7, entry.refused.recorded.missing / other_run) in tests/r6/runner/recorded_inputs_no_peek.cpp
- [x] T007 [US2] Review every repository match and add allow-list rows with reasons in tests/r6/r7/no-peek-intermediates.json

## Phase 4: User Story 3 - regeneration (P2)

- [x] T008 [US3] Registry tests/r6/r7/regeneration.json (one capture per tests/evidence/entries/*/real; regenerate or not_regenerated with reason)
- [x] T009 [US3] Check FR-001..004 with the planted stale copy and stale pin in tests/r6/runner/fixture_regeneration.cmake

## Phase 5: User Story 4 - kit and residual check (P2)

- [x] T010 [P] [US4] Residual template tests/r6/r7/residual_template.py
- [x] T011 [P] [US4] Planted-callable to planted-fixture mapping tests/r6/r7/planted-fixture-kit.json
- [x] T012 [US4] Residual check RS-001..004 (planted site in neither place fails; unconverted entries pending) in tests/r6/runner/residual_python.cmake

## Phase 6: Polish

- [x] T013 Add fixture_regeneration.cmake and residual_python.cmake to the cmake-scripts honesty reason in tests/r6/end_user_paths/honesty-reasons.json
- [x] T014 Build and run the four tests plus governance.r7_test_oracle_allowlist and governance.test_honesty (quickstart.md); 4/4 pass

## Dependencies

T001 first; US1-US4 independent afterwards; T014 last. MVP: US1 + US2.
