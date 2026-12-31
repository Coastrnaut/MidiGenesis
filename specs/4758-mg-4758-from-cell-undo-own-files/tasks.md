# Tasks: A failed record from a cell removes only its own files

**Input**: Design documents from `specs/4758-mg-4758-from-cell-undo-own-files/`

**Tests**: required, with a plant (plan.md, Plants).

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: core.from_cell_undo no. 711 and cli.factory_from_cell no. 3968 Passed. "g34d" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand on 2026-12-30.

## Phase 1: Setup

- [x] T001 (gate 32; g34d) Register `core.from_cell_undo` (program `from_cell_undo_check`) in `tests/core/CMakeLists.txt`

## Phase 2: Foundational

- [x] T002 (gate 32; g34d) Add `removeOwnRecordFiles` to `include/midigenesis/orchestration/factory_record.h` and `src/orchestration/factory_record.cpp` (FR-004, FR-005)
- [x] T003 (gate 32; g34d) Add `stepForTest` to `FromCellInput` in `include/midigenesis/orchestration/factory_from_cell.h`

## Phase 3: User Story 1 - Another record appears first (P1)

**Goal**: the foreign record survives. **Independent test**: a foreign `record.json` between the look and the first write.

- [x] T004 (gate 32; g34d) [US1] Test in `tests/core_standalone/from_cell_undo_check.cpp`: a foreign record and a further file appear at `folder_checked`, with a missing and with an empty folder; refused, all bytes unchanged (FR-001, FR-002, SC-001)
- [x] T005 (gate 32; g34d) [US1] Remove nothing before the own header is in place in `src/orchestration/factory_from_cell.cpp`

## Phase 4: User Story 2 - A later failure removes only what this call wrote (P1)

**Goal**: clean start again, foreign files kept. **Independent test**: a foreign file with a needed name.

- [x] T006 (gate 32; g34d) [US2] Test in `tests/core_standalone/from_cell_undo_check.cpp`: a failure after the header without foreign files, in a folder made here and in one that was there; then the same call succeeds (FR-004, FR-006, SC-002)
- [x] T007 (gate 32; g34d) [US2] Test in `tests/core_standalone/from_cell_undo_check.cpp`: a foreign file with a needed name, a foreign event, a changed own file (FR-003, FR-005, FR-007)
- [x] T008 (gate 32; g34d) [US2] Keep the list of own files, create each with `saveNew`, clean up by the list in `src/orchestration/factory_from_cell.cpp` (FR-003, FR-004, FR-006, FR-007)

## Phase 5: Polish

- [x] T009 (g34d: the plant was red on 2026-12-26, logs in C:/GIT/MidiGenesis-tmp/w-4757/logs) Plant P3 in `C:/GIT/MidiGenesis-tmp/w-4757/plants/`: today's clean-up turns the foreign cases red; log kept there
- [x] T010 (gate 32; g34d) Run `core.from_cell_undo` and the unchanged `cli.factory_from_cell` (`tests/cli/factory_from_cell.cmake`) (FR-008, SC-003)

## Dependencies

MG-4757 T003 and T008 first. T001 to T003, then US1, US2, polish. One test file and one source file, so no task runs in parallel.

## Implementation Strategy

US1 alone already stops the loss of a foreign record; US2 keeps the clean-up useful.
