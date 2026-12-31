---
description: "Task list for MG-3785: the package check names how a program really ended"
---

# Tasks: The package check names how a program really ended

**Input**: `specs/3785-mg-3785-package-check-loader-status/`. **Tests**: required and first.
**Rule**: a task is ticked only from a build or test log, which its line then names.
**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4; every named test Passed there. "g34d" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 1 (kept as reads-g34d-block1.md, sha256 e95547ca30), read at cd0451833d. "Loader status" is build.package_check_loader_status no. 3720. Ticked by hand on 2026-12-30.

## Phase 1: User Story 1 - The report says what stopped the program (P1, MVP)

**Goal**: status and missing DLL in the line. **Independent test**: build.package_check_loader_status and the package check's own cases. No setup is needed.

- [x] T001 (gate 32: loader status; g34d) [US1] Test of a start: status, ordinary code, crash, in `tests/repo_check/drivers/package-check-loader-status.cmake`, registered in `tests/repo_check/batches/r6-281.cmake`, `tests/windows_only.cmake` and `tests/governance/gate_core_step/core-step-dropped-tests.tsv` (FR-001, FR-004, FR-006)
- [x] T002 (gate 32: backlog.cap_0270.ac05_packaged_start_smoke no. 3719; g34d) [P] [US1] Only the status is accepted in `tests/repo_check/drivers/cap0270-packaged-start-smoke.cmake` (FR-001, FR-002)
- [x] T003 (gate 32: governance.qt_attribution no. 3714; g34d) [US1] Cases for the line and the missing DLL in `tools/repo_check/checks/check_package.cpp` (FR-002, FR-003)
- [x] T004 (gate 32: loader status; g34d) [US1] `cmake/start_clean.cmake`, called by `cmake/check_package.cmake` (FR-001, FR-006, FR-007)
- [x] T005 (gate 32: governance.qt_attribution no. 3714; g34d) [US1] Move the DLL list to `tools/repo_check/checks/pe_imports.h` and use it in `tools/repo_check/checks/check_package.cpp` (FR-002, FR-003)

## Phase 2: User Story 2 - The report leaves nothing out (P2)

**Goal**: number of starts, caller's variables. **Independent test**: the same.

- [x] T006 (gate 32: governance.qt_attribution no. 3714; g34d) [US2] Case `launch_records_missing` and the check in `tools/repo_check/checks/check_package.cpp` (FR-005)
- [x] T007 (gate 32: loader status; g34d) [US2] The caller's variables before and after a start, in `tests/repo_check/drivers/package-check-loader-status.cmake` (FR-007)

## Phase 3: Polish

- [x] T008 (text: docs/guides/build.md:120-121; g34d; the owner's answer of 12-30 21:08 on text-only boxes, closeout/owner-answers-gate-17.txt) One sentence in `docs/guides/build.md`
- [x] T009 (tests/test-audit.tsv:6566; gate 32: governance.test_audit_selftest no. 3589, governance.test_audit_planted no. 3590; g34d) Renew the generated list `tests/test-audit.tsv` for the new test (before the gate, by the lead)
- [x] T010 (gate 32: loader status, backlog.cap_0270.ac05_packaged_start_smoke no. 3719, governance.qt_attribution no. 3714, governance.r6_install_without_python no. 3718; lab_bin of quickstart.md has no test of that name in the gate; g34d) Build and run the test selection of `quickstart.md` green

## Dependencies

T001, T002, T003 and T007 first, then T004 to T006 and T008; T009 and T010 last. Story 2 needs T004 of story 1.

**In parallel**: T001 and T002 (different files); T004 and T005 after them. T003, T005 and T006 share one file, one after the other.

**Order of delivery**: story 1 alone is of use (the report names the cause); story 2 closes the gaps in the count and in the caller's variables.
