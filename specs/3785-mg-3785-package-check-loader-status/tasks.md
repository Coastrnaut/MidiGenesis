---
description: "Task list for MG-3785: the package check names how a program really ended"
---

# Tasks: The package check names how a program really ended

**Input**: `specs/3785-mg-3785-package-check-loader-status/`. **Tests**: required and first.
**Rule**: a task is ticked only from a build or test log, which its line then names.

## Phase 1: User Story 1 - The report says what stopped the program (P1, MVP)

**Goal**: status and missing DLL in the line. **Independent test**: build.package_check_loader_status and the package check's own cases. No setup is needed.

- [ ] T001 [US1] Test of a start: status, ordinary code, crash, in `tests/repo_check/drivers/package-check-loader-status.cmake`, registered in `tests/repo_check/batches/r6-281.cmake`, `tests/windows_only.cmake` and `tests/governance/gate_core_step/core-step-dropped-tests.tsv` (FR-001, FR-004, FR-006)
- [ ] T002 [P] [US1] Only the status is accepted in `tests/repo_check/drivers/cap0270-packaged-start-smoke.cmake` (FR-001, FR-002)
- [ ] T003 [US1] Cases for the line and the missing DLL in `tools/repo_check/checks/check_package.cpp` (FR-002, FR-003)
- [ ] T004 [US1] `cmake/start_clean.cmake`, called by `cmake/check_package.cmake` (FR-001, FR-006, FR-007)
- [ ] T005 [US1] Move the DLL list to `tools/repo_check/checks/pe_imports.h` and use it in `tools/repo_check/checks/check_package.cpp` (FR-002, FR-003)

## Phase 2: User Story 2 - The report leaves nothing out (P2)

**Goal**: number of starts, caller's variables. **Independent test**: the same.

- [ ] T006 [US2] Case `launch_records_missing` and the check in `tools/repo_check/checks/check_package.cpp` (FR-005)
- [ ] T007 [US2] The caller's variables before and after a start, in `tests/repo_check/drivers/package-check-loader-status.cmake` (FR-007)

## Phase 3: Polish

- [ ] T008 One sentence in `docs/guides/build.md`
- [ ] T009 Renew the generated list `tests/test-audit.tsv` for the new test (before the gate, by the lead)
- [ ] T010 Build and run the test selection of `quickstart.md` green

## Dependencies

T001, T002, T003 and T007 first, then T004 to T006 and T008; T009 and T010 last. Story 2 needs T004 of story 1.

**In parallel**: T001 and T002 (different files); T004 and T005 after them. T003, T005 and T006 share one file, one after the other.

**Order of delivery**: story 1 alone is of use (the report names the cause); story 2 closes the gaps in the count and in the caller's variables.
