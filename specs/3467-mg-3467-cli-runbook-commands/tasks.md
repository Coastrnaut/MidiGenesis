# Tasks: CLI backend runbook commands (MG-3467)

## Phase 1: User Story 2 - The page cannot drift (P1)

- [X] T001 [US2] `mg_real_run --help` from optionNamesFor in run(), tests/tools/real_validation.cpp (FR-002)
- [X] T002 [US2] mg_real_run rule (command line + options) and REAL_RUN help read in tests/evidence/cli_backend/runbook.cmake (FR-003)
- [X] T003 [P] [US2] Fixtures real-run-ok.md, bad-real-run-option.md, bad-real-run-command.md and their self-test cases (FR-004)
- [X] T004 [US2] Pass REAL_RUN when the mg_real_run target exists in tests/evidence/cli_backend/cli_backend.cmake

## Phase 2: User Story 1 - Commands to type (P1)

- [X] T005 [US1] Preflight and `--backend cli` lines in docs/lab/engineering/runs/cli-backend-runbook.md (FR-001)

## Phase 3: Polish

- [X] T006 Build and run `^docs\.cli_runbook` and `test_real_validation_authz` (SC-001, SC-002, FR-005)

Converge 2026-12-18: all tasks done; targeted tests passed in the slot (build/t3.log: 461 of 461, including this feature's tests).
