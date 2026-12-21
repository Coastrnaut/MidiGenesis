# Tasks: Reach the speed targets of the kill census and the catalog sufficiency check

**Input**: Design documents from `specs/3821-mg-3821-census-catalog-speed-targets/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md

**Tests**: the five named tests are the feature. A task is ticked only after it was built and run.

## Phase 1: Setup

- [X] T001 Record the times before the change from the gate logs of 2026-12-20 and 2026-12-21, and one run on this slot, in specs/3821-mg-3821-census-catalog-speed-targets/evidence/timing.md (FR-009)

## Phase 2: Foundational

- [X] T002 Write the tally in tests/cli/studio/case_tally.h: rows of kind, required and run; "<kind>: ran <run> of <required>"; "an empty tally is a problem too"; the self check with one case taken away (FR-005, FR-007)

## Phase 3: User Story 2 - A skipped case fails the test (P1)

**Goal**: both tests fail when a case is left out.
**Independent Test**: leave one case out of each in a temporary build.

- [X] T003 [US2] Compare the census with 5 line kills, 2 commit kills, 2 planted failures, 1 per-line run and 1 reference run for each song in tests/cli/studio/script/kill_census.cpp (FR-005)
- [X] T004 [US2] Recount the catalog's requirement apart from the planning loop, count each case as it runs, and compare, in tests/cli/studio/catalog/catalog_check.cpp (FR-006)

## Phase 4: User Story 1 - The two slowest checks end within their targets (P1)

**Goal**: same cases, less time.
**Independent Test**: run the five tests together and compare their counts with those before.

- [X] T005 [US1] Start children through `runBounded` in tests/cli/studio/script/kill_census.cpp and tests/cli/studio/catalog/catalog_check.cpp; shell examples keep their shell (FR-002)
- [X] T006 [US1] Run 3 songs side by side with report, failures and counters kept per song and joined in song order in tests/cli/studio/script/kill_census.cpp (FR-003)
- [X] T007 [US1] Declare PROCESSORS 3 in tests/cli/CMakeLists.txt and 4 in tests/cli/studio/catalog/catalog.cmake (FR-004)
- [X] T008 [US1] Print the duration beside the target as a reading in both programs (FR-008)

## Phase 5: Polish and proof

- [X] T009 Build `mg_core_tests` and `mg_qt_tests`; run the five tests together; compare the counts with those before (SC-002); add the times and the load to evidence/timing.md (FR-009)
- [X] T010 Planted faults: one census case and one catalog example left out in a temporary build; record the failing lines in specs/3821-mg-3821-census-catalog-speed-targets/evidence/planted.md (SC-003)
- [X] T011 Remove the plants, rebuild and rerun

## Dependencies

T002 before T003 and T004; T003 before T006 (same file). T009 needs all code, T010 needs T009, T011 needs T010.
Nothing is marked [P]: the stories share two files.

## Implementation Strategy

Story 2 first: the guard against skipped cases exists before anything is made faster.
