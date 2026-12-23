# Tasks: Planted cases for the revision role's refusals

**Input**: design documents in `specs/3076-mg-3076-additions-mg-217-eng/`

**Tests**: written and compiled, not run; every run is deferred to the final test run.

## Phase 1: Setup

- [X] T001 Register `backlog.mg_3076.ac01_planted_rejections` and `backlog.mg_3076.ac01_outside_and_distance` in tests/qt/CMakeLists.txt,
  with their rows in tests/test-audit.tsv

## Phase 2: Foundational

- [X] T002 Move `jaccardDistance` and `outsideUnchanged` unchanged to src/orchestration/specialists/revision_checks.h and use them in
  src/orchestration/specialists/revision_specialist.cpp (FR-006)

## Phase 3: User Story 1 - Know that a bad variant is thrown away (P1)

**Goal**: a planted refusal per check. **Independent test**: the two slots.

- [X] T003 [US1] Write the slot `rejectsPlantedVariants` in tests/unit/test_orch_revision.cpp (FR-001, FR-002, FR-003, SC-001, SC-002)
- [X] T004 [US1] Write the slot `outsideAndDistance` in tests/unit/test_orch_revision.cpp (FR-004, FR-005, SC-002)

## Phase 4: Polish

- [X] T005 Compile the touched targets, warnings as errors
- [X] T006 Run the new tests (run deferred to the final test run) (met: backlog.mg_3076.ac01_outside_and_distance and backlog.mg_3076.ac01_planted_rejections passed in the gate on 2545c2dbc6, judged by the independent reader 2026-12-23)

## Dependencies

Phase 2 before 3.

## Implementation Strategy

One commit.

## Phase 5: Convergence

- [X] T007 Plant a song with one track more in `outsideAndDistance` of tests/unit/test_orch_revision.cpp per the edge case "a track more or less" and FR-004 (partial)
- [X] T008 Assert the seeds of the thrown-away variants in `rejectsPlantedVariants` of tests/unit/test_orch_revision.cpp per FR-006 (partial)
