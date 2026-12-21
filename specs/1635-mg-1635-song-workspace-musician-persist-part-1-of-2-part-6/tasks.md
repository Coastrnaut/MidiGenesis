# Tasks: Rebuilding the song library keeps a damaged list

**Input**: design documents in this folder. **Tests**: asked for by the acceptance text; written and compiled, not run in this build phase.

## Phase 1: Setup

No setup task: the folders, targets and test drivers exist.

## Phase 2: Foundational

- [X] T001 Add `keepDamagedLibrary` to `include/midigenesis/workspace/library_index.h` and `src/workspace/library_index.cpp` (FR-002, FR-003, FR-004)

## Phase 3: User Story 1 - Nothing is lost when the list is damaged (P1)

**Independent test**: the test task of this phase.

- [X] T002 [US1] Write `tests/workspace_qt/test_ws_cli_library.cpp` and register `backlog.cap_0228.ac07_library_rebuild_keeps_corrupt_copy` (FR-001 to FR-006)
- [X] T003 [US1] Keep the copy and print its path in `library rebuild` in `src/cli_ws/ws_cli.cpp` (FR-002 to FR-005)

## Phase 4: Polish

- [X] T004 Describe the kept copy in `docs/cli/README.md`
- [X] T005 Add rows to `tests/test-audit.tsv`
- [X] T006 Compile midigenesis_ws and the test program without warnings
- [x] T007 Run `backlog.cap_0228.ac07_library_rebuild_keeps_corrupt_copy` (left to the final test run) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Phase 5: Corrections after the second reader's review (2026-12-13)

- [X] T008 Name the kept copy when the new library cannot be written, in `src/cli_ws/ws_cli.cpp` (FR-007)

## Dependencies

Phase 2 first. Within a story the test is written before the code. The last tasks follow in order.

## Parallel example

The documents can be written beside the code; they are other files.

## Implementation strategy

The first story is useful alone.
