# Tasks: Result cells store the billed charge and the settings (MG-3526)

**Input**: spec.md, plan.md, data-model.md, contracts/factory-cells.md

## Phase 1: Core

- [x] T001 Add kBenchCellSchema, benchState, benchPart and the reader declarations to include/midigenesis/ai/factory.h (FR-001, FR-003)
- [x] T002 Build the bench part in src/ai/factory/factory_cells.cpp (charge per route, estimate, settings, reached_model) (FR-001, FR-004)

## Phase 2: User Story 1 - cells carry their part (P1)

- [x] T003 [US1] Write the bench part with the record before the send (stopped) and with the final record in src/ai/factory/factory_run.cpp (FR-002)
- [x] T004 [US1] tests/core_standalone/factory_cells_check.cpp: planted run with ok, failed and refused cells; every record complete with the expected states; pin and plan sha equal to a run without the change of inputs (SC-001, SC-004)

## Phase 3: User Story 2 - the reader (P1)

- [x] T005 [US2] readRunCells (every planned cell, not_run, old, unreadable record) and checkBenchCellsJsonl (incomplete, cut, empty, old) in src/ai/factory/factory_cells.cpp (FR-005, FR-006, FR-008)
- [x] T006 [US2] `factory cells --run DIR | --check FILE` in src/cli/factory_batch_cli.cpp and the usage text (FR-005, FR-006, FR-007)
- [x] T007 [US2] Tests for the reader with planted incomplete, cut, empty and old lines and an old record (SC-002, SC-003); register core.factory_cells in tests/core/CMakeLists.txt

## Phase 4: Polish

- [x] T008 docs/cli/README.md factory usage; targeted tests green (core.factory_*, cli factory tests)

## Phase 5: Convergence

- [x] T009 Add a CLI test of `factory cells` (--check on planted complete, incomplete and cut files; --run on a folder that is not a run) per US2/AC1-4 (partial)
