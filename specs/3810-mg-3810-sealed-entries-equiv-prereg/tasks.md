# Tasks: Sealed entries are refused by equiv run and by a prereg that points at them (MG-3810)

**Input**: `specs/3810-mg-3810-sealed-entries-equiv-prereg/` (plan, spec, research, data-model, contracts/cli.md)

**Tests**: named by the acceptance, so they are part of the work. Planted roots only.

## Phase 1: Setup

- [x] T001 Plant the sealed list in the planted roots that already run a prereg or an equivalence run: tests/evidence/equiv/refuses.cmake, tests/r6/r7/run_harness.cpp, and the scripts below tests/r6/operator/ and tests/r6/r7/op_harness.cpp that run a prereg

## Phase 2: Foundational

- [x] T002 In tools/evidence/status_guard.h and tools/evidence/status_guard.cpp add the refusal for sealed ids only (exit 7, `evidence.refused.sealed`) and the two text rules of data-model.md: "an id with no letter or digit directly before or after it, letter case ignored", and "points to"

## Phase 3: User Story 1 - an equivalence run never starts a sealed entry (P1)

**Goal**: FR-001, FR-002. **Independent test**: `evidence.sealed_equiv_run_refused`.

- [x] T003 [US1] Add mode `sealed` to tests/evidence/equiv/refuses.cmake (E43, e63, an id only the planted list holds, a runner argument, a missing list; no marker, no folder; control: E90, recorded as paid, runs both sides, FR-008) and register `evidence.sealed_equiv_run_refused` in tests/evidence/CMakeLists.txt
- [x] T004 [US1] Call the guard in tools/evidence/equiv_run.cpp after the argument checks and before the first folder or process

## Phase 4: User Story 2 - a prereg cannot stand in for a sealed entry (P1)

**Goal**: FR-003. **Independent test**: `evidence.sealed_prereg_entry_refused`.

- [x] T005 [US2] Write tests/evidence/sealed_prereg/sealed_prereg.cmake, mode `entry`: each naming form of data-model.md for E43 and E63, an unfrozen one, a missing list, and controls that run (a mention in prose, E430), and register `evidence.sealed_prereg_entry_refused` in tests/evidence/CMakeLists.txt
- [x] T006 [US2] Call the guard in tools/evidence/run_prereg.cpp after the path check and before the lock is read

## Phase 5: User Story 3 - a prereg cannot start a sealed entry's analysis (P1)

**Goal**: FR-004. **Independent test**: `evidence.sealed_prereg_script_refused`.

- [x] T007 [US3] Add mode `script` to tests/evidence/sealed_prereg/sealed_prereg.cmake: a pointer in each of the three files and in each path form, and a control that points to e42 and runs; register `evidence.sealed_prereg_script_refused` in tests/evidence/CMakeLists.txt
- [x] T008 [US3] Read `prereg.md`, `run.py` and `fixtures.json` for pointers in tools/evidence/run_prereg.cpp

## Phase 6: Polish

- [x] T009 Add the three test rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [ ] T010 Build mg_evidence and mg_evidence_poll and the touched test programs; run the three tests, the guard, equiv and prereg tests and the governance checks of the test list
- [ ] T011 Fail-check each test with its guard call removed and record the results in specs/3810-mg-3810-sealed-entries-equiv-prereg/quickstart.md

## Dependencies and order

T001 and T002 first; then US1, US2 and US3 in any order (T007 and T008 extend the files of T005 and T006); then T009 to
T011. US1 and US2 touch different files and can be done in parallel.

## Strategy

US1 alone already closes the path that runs old code. US2 and US3 close the prereg.
