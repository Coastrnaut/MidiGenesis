# Tasks: MG-356 Persistence end-to-end

**Input**: `specs/356-mg-356-persistence-end-to-end/`.
**Tests**: the matrix is the deliverable; its first run is recorded under `.autonomy/evidence/MG-356/`.

## Phase 1: Setup

- [X] T001 Record the base commit in `.autonomy/evidence/MG-356/source-revision.txt`

## Phase 2: Foundational

- [X] T002 Write the Qt-free fingerprint `tests/support/persistence_fingerprint.h` (FR-001 fields, events excluded)
- [X] T003 Write the child `tests/tools/workspace_e2e_child.cpp` with stages `brief intent dispatched receipt candidate approved undone edited` through the production paths and the stand-in request log

## Phase 3: User Story 1 - nothing acknowledged is lost (P1)

- [X] T004 [US1] Write `tests/workspace_qt/test_workspace_persistence_e2e.cpp`: per stage kill, reopen, fingerprint equality and the data-model counts (FR-007); register child and test (RUN_SERIAL) in `tests/workspace_saving.cmake`; record the first run

## Phase 4: User Story 2 - no automatic network (P1)

- [X] T005 [US2] Assert request-log line counts before kill, after reopen and after the round trip, and that the dispatched attempt stays `dispatched`

## Phase 5: User Story 3 - archive round trip (P2)

- [X] T006 [US3] Export and import after every restart and compare the imported fingerprint

## Phase 6: Polish

- [X] T007 Sensitivity case (changed proposal status changes the fingerprint)
- [X] T008 Research note `docs/round3/research/mg-356-persistence-end-to-end.md` (S459 reused); research checks
- [X] T009 Release build, targeted and regression ctest, core build and core ctest (-j 16); evidence README; commit

## Requirement mapping

| Requirement | Tasks |
|---|---|
| FR-001 | T002 |
| FR-002, FR-003 | T003, T004 |
| FR-004 | T005 |
| FR-005 | T006 |
| FR-006 | T003 |
| FR-007 | T004, T007 |

## Optional real validation (separate, not claimed)

- Hardware power cut during each stage (MG-351 scope).
