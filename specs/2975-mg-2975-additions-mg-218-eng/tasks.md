# Tasks: The coordinator holds its windows, refusals and limits

**Input**: Design documents from `specs/2975-mg-2975-additions-mg-218-eng/`

## Phase 1: Setup

- [ ] T001 Register the three `backlog.mg_2975.*` tests in tests/task_runs.cmake

## Phase 2: User Story 1 - Each specialist stays in its window (P1)

**Independent test**: mode `windows`.

- [ ] T002 [US1] Mode `windows` in tests/core_standalone/coordinator_limits_check.cpp: stage, one window per role, footprint inside, planted records (FR-001, FR-006, SC-001)

## Phase 3: User Story 2 - A proposal that cannot be used is refused (P1)

**Independent test**: mode `invalid`.

- [ ] T003 [US2] Mode `invalid` in tests/core_standalone/coordinator_limits_check.cpp: stale, failed trial run, no effect, one good, planted records (FR-002, FR-006, SC-002)

## Phase 4: User Story 3 - Limits hold, and a stop is heard (P1)

**Independent test**: mode `limits`.

- [ ] T004 [US3] Mode `limits` in tests/core_standalone/coordinator_limits_check.cpp: calls per role 0, 1, 2; output tokens; 20 stops from a second thread; planted records (FR-003, FR-004, FR-005, FR-006, SC-003, SC-004)

## Phase 5: Polish

- [ ] T005 Mend src/orchestration/coordinator.cpp if a judge finds a gap; else record that none was found
- [ ] T006 Build, run, record in specs/2975-mg-2975-additions-mg-218-eng/evidence/run.md (SC-005)

## Dependencies

T001 to T004 in one file each after the other; T005 and T006 last.

## Implementation strategy

The stories are independent; each is one mode.
