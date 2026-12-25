# Tasks: A failed record from a cell removes only its own files

**Input**: Design documents from `specs/4758-mg-4758-from-cell-undo-own-files/`

**Tests**: required, with a plant (plan.md, Plants).

## Phase 1: Setup

- [ ] T001 Register `core.from_cell_undo` (program `from_cell_undo_check`) in `tests/core/CMakeLists.txt`

## Phase 2: Foundational

- [ ] T002 Add `removeOwnRecordFiles` to `include/midigenesis/orchestration/factory_record.h` and `src/orchestration/factory_record.cpp` (FR-004, FR-005)
- [ ] T003 Add `stepForTest` to `FromCellInput` in `include/midigenesis/orchestration/factory_from_cell.h`

## Phase 3: User Story 1 - Another record appears first (P1)

**Goal**: the foreign record survives. **Independent test**: a foreign `record.json` between the look and the first write.

- [ ] T004 [US1] Test in `tests/core_standalone/from_cell_undo_check.cpp`: a foreign record and a further file appear at `folder_checked`, with a missing and with an empty folder; refused, all bytes unchanged (FR-001, FR-002, SC-001)
- [ ] T005 [US1] Remove nothing before the own header is in place in `src/orchestration/factory_from_cell.cpp`

## Phase 4: User Story 2 - A later failure removes only what this call wrote (P1)

**Goal**: clean start again, foreign files kept. **Independent test**: a foreign file with a needed name.

- [ ] T006 [US2] Test in `tests/core_standalone/from_cell_undo_check.cpp`: a failure after the header without foreign files, in a folder made here and in one that was there; then the same call succeeds (FR-004, FR-006, SC-002)
- [ ] T007 [US2] Test in `tests/core_standalone/from_cell_undo_check.cpp`: a foreign file with a needed name, a foreign event, a changed own file (FR-003, FR-005, FR-007)
- [ ] T008 [US2] Keep the list of own files, create each with `saveNew`, clean up by the list in `src/orchestration/factory_from_cell.cpp` (FR-003, FR-004, FR-006, FR-007)

## Phase 5: Polish

- [ ] T009 Plant P3 in `C:/GIT/MidiGenesis-tmp/w-4757/plants/`: today's clean-up turns the foreign cases red; log kept there
- [ ] T010 Run `core.from_cell_undo` and the unchanged `cli.factory_from_cell` (`tests/cli/factory_from_cell.cmake`) (FR-008, SC-003)

## Dependencies

MG-4757 T003 and T008 first. T001 to T003, then US1, US2, polish. One test file and one source file, so no task runs in parallel.

## Implementation Strategy

US1 alone already stops the loss of a foreign record; US2 keeps the clean-up useful.
