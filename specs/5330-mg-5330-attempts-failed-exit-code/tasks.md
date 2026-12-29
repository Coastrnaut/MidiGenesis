---
description: "Task list for MG-5330: every attempt failed ends with the exit code of a refused plan"
---

# Tasks: Every attempt failed ends with the exit code of a refused plan

**Input**: `specs/5330-mg-5330-attempts-failed-exit-code/`. **Tests**: required and first.
**Rule**: a task is ticked only from a build or test log, which its line then names.

## Phase 1: User Story 1 - A script sees that the plan is at fault (P1, MVP)

**Goal**: exit 5. **Independent test**: the best-of-N check of MG-1406. No setup or foundation is needed.

- [ ] T001 [US1] Ask for exit 5 and the unchanged message in `tests/cli/studio/song/best_of_n_check.cpp` (FR-001, FR-002); red at the commit of this test
- [ ] T002 [US1] Ask the table for 5 in `tests/cli/studio/core/studio_core_check.cpp` (FR-001)
- [ ] T003 [US1] Add the row in studioErrorCodes and exitCodeFor in `src/cli/studio/studio_core.cpp` (FR-001)
- [ ] T004 [P] [US1] Add the row to the table "Error codes" in `docs/cli/README.md` (FR-003)

## Phase 2: Polish

- [ ] T005 Build and run the test selection of `quickstart.md` green

## Dependencies

T001 and T002 first (red), then T003; T004 at any time; T005 last.
