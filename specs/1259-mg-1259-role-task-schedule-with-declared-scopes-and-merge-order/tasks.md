# Tasks: Role-task schedule with declared scopes and merge order (MG-1259)

**Input**: spec.md, plan.md, data-model.md, contracts/role-schedule.md
**Tests**: required by the ledger ACs.

## Phase 1: Setup

- [X] T001 Register test program `role_schedule_check` and CTest `core.role_task_schedule` (PASS_REGULAR_EXPRESSION "role_schedule_check: OK") in tests/workspace/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Create include/midigenesis/orchestration/role_schedule.h: RoleScheduleEntry { key, role, tracks (empty = all), firstBar, lastBar (1-based inclusive), mergePosition (1..n) }, RoleSchedule, validateRoleSchedule, runScheduledBatch, roleScheduleCard, roleScheduleCardJson

## Phase 3: User Story 1 - refusal before any call (P1)

**Independent test**: `core.role_task_schedule` case ac1 (0 calls) and the planted failure (2 calls).

- [X] T003 [US1] Implement validateRoleSchedule in src/orchestration/role_schedule.cpp with the refusal order "orch.schedule.duplicate" (repeated key), "orch.schedule.scope" (firstBar < 1 or lastBar < firstBar), "orch.schedule.merge_order" (positions not exactly {1..n}), "orch.schedule.overlap" (intersecting tracks, empty = all, and intersecting bars; message names both roles, shared tracks or "all tracks", bars "<lo>-<hi>"; pairs in merge order)
- [X] T004 [US1] Implement runScheduledBatch in src/orchestration/role_schedule.cpp: validate, then "orch.schedule.unscheduled" when a job key has no entry or an entry has no job, all before calling runParallelBatch; then sort jobs by merge position, set each job scope to IngestScope::bars(role, firstBar, lastBar, tracks) and call runParallelBatch
- [X] T005 [US1] tests/workspace/role_schedule/role_schedule_check.cpp case ac1: melody_specialist and lead_composer both on Lead bars 9-16 with a counting mock provider called from the job work; refusal orch.schedule.overlap naming both roles and "9-16"; count 0; all-tracks entry vs Bass 12-13 refused; each other refusal code
- [X] T006 [US1] Planted failure in the same file: the same two jobs through runParallelBatch directly call the provider twice and end with a conflict

## Phase 4: User Story 2 - disjoint run and plan card (P1)

- [X] T007 [US2] Implement roleScheduleCard ("<pos>. <role>: <tracks joined by ', ' | all tracks>, bars <a>-<b>", merge order) and roleScheduleCardJson ([{position, key, role, tracks, first_bar, last_bar}]) in src/orchestration/role_schedule.cpp
- [X] T008 [US2] Case ac2 in tests/workspace/role_schedule/role_schedule_check.cpp: bass_specialist Bass 9-16 (position 1) and melody_specialist Lead 9-16 (position 2) both merge, 2 calls, report order bass then lead; card lines exactly "1. bass_specialist: Bass, bars 9-16" and "2. melody_specialist: Lead, bars 9-16"; a result writing Lead bar 3 is quarantined; an empty schedule with no jobs runs nothing

## Phase 5: Polish

- [X] T009 Build Release through the build token and run `core\.role_task_schedule` and `core\.parallel_roles_standalone` (run deferred to the final test run) (met: built and run by the gate on 2545c2dbc6, not by a token run; both passed, judged by the independent reader 2026-12-23)

## Dependencies

T001, T002 -> T003 -> T004 -> T005, T006 -> T007 -> T008 -> T009.

## Implementation strategy

MVP = US1 (refusal before any call); US2 adds the card and the disjoint run.
