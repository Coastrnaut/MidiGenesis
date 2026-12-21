# Tasks: Back up, archive and restore a song from the command line

**Input**: design documents in this folder. **Tests**: asked for by the acceptance text; written and compiled, not run in this build phase.

## Phase 1: Setup

No setup task: the folders, targets and test drivers exist.

## Phase 2: Foundational

None.

## Phase 3: User Story 1 - Get a damaged or lost song back (P1)

**Independent test**: the test task of this phase.

- [X] T001 [US1] Write `tests/workspace_qt/test_ws_cli_backup.cpp` and register `backlog.cap_0232.ac01_ws_cli_backup_restore_as_new`: backup, restore, existing targets, a changed byte, unchanged original (FR-001, FR-003 to FR-007)
- [X] T002 [US1] Add `backup` and `restore` to `src/cli_ws/ws_cli.cpp` (FR-001, FR-003 to FR-007)
- [X] T003 [US1] Name the new command in the advice of `validate` in `src/cli_ws/ws_cli.cpp` and in `tests/workspace_qt/test_ws_cli.cpp` (FR-008)

## Phase 4: User Story 2 - One file to take along (P2)

**Independent test**: the test task of this phase.

- [X] T004 [US2] Add the archive format to `export` in `src/cli_ws/ws_cli.cpp` and cover it in `tests/workspace_qt/test_ws_cli_backup.cpp` (FR-002, FR-003, FR-009)

## Phase 5: Polish

- [X] T005 Describe the commands in `docs/cli/README.md` and `docs/lab/reference/guides/workspace-cli.md`; add them to `tests/cli/studio/audit/coverage-map.json` and the generated action list
- [X] T006 Add rows to `tests/test-audit.tsv`
- [X] T007 Compile midigenesis_ws and the test programs without warnings
- [x] T008 Run `backlog.cap_0232.ac01_ws_cli_backup_restore_as_new`, `test_ws_cli` (left to the final test run) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Phase 6: Corrections after the second reader's review (2026-12-13)

- [X] T009 Print what is left out and refuse targets inside a song's folder in `src/cli_ws/ws_cli.cpp`, with cases in `tests/workspace_qt/test_ws_cli_backup.cpp` and both documents (FR-010, FR-011)

- [X] T010 Take away the parent folders made for a restore that fails, in `src/workspace/restore.cpp` (FR-004)

## Dependencies

Phase 2 first. Within a story the test is written before the code. The last tasks follow in order.

## Parallel example

The documents can be written beside the code; they are other files.

## Implementation strategy

The first story is useful alone; the second follows on it.
