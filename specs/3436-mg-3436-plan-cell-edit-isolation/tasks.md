# Tasks: Plan cell edit recompiles other cells byte-identically (MG-3436)

**Input**: spec.md, plan.md, contracts/cell-scope.md. Tests are requested by the acceptance text.

## Phase 1: Foundational (shared with MG-3437, own commit)

- [X] T001 Declare `BarScope`, `CellTicks`, `parseBarScope`, `barScopeText`, `locateCell` and `outsideBytes` in include/midigenesis/midi/smf_doc.h per contracts/cell-scope.md (FR-001, FR-002, FR-004, FR-007)
- [X] T002 Implement them in src/midi/smf_doc.cpp with integer arithmetic only

## Phase 2: User Story 2 - one way to name a cell (P1)

Independent test: the located ticks of every plan cell equal the plan's section ticks.

- [X] T003 [US2] Add `planCellBars(document, track, section)` to include/midigenesis/mgl/compiler.h and src/mgl/compiler.cpp: timeline score bar plus 1 (FR-003), unknown names `smf.scope.unknown_cell`
- [X] T004 [US2] In tests/core_standalone/mgl_cell_isolation_check.cpp: syntax table (accepted and refused texts), unknown and doubled track, odd metre, located ticks of every cell with a pickup and a metre change (SC-003)

## Phase 3: User Story 1 - change one cell, keep the rest (P1)

Independent test: outside bytes equal after each one-cell edit, different after each planted change.

- [X] T005 [US1] In the same file: edit each cell of two plans in turn (plain plan; plan with pickup, metre change, tension, cadence and a theme track), recompile with the same seed, require equal outside bytes and different notes inside (FR-005, SC-001)
- [X] T006 [US1] In the same file: five planted changes outside the cell (note, controller, tempo, track name, held-over note end), each detected (SC-002)

## Phase 4: Polish

- [X] T007 Register `core.mgl_cell_isolation` in tests/generators/CMakeLists.txt; Release build compiles without new warnings
- [X] T008 Run `core.mgl_cell_isolation` and the MGL golden tests (run deferred to the final test run) (met: core.mgl_cell_isolation, and the MGL tests with recorded results core.r6_mgl_version_corpus, regression.x1_census, cli.mgl_corpus_reproduce and test_mgl_corpus passed in the gate on 2545c2dbc6, judged by the independent reader 2026-12-23)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008. MVP: T001..T005.

## Phase 5: Convergence

- [X] T009 Say what a cell after the end of the song means (amendments/001.md) and add the case to tests/core_standalone/mgl_cell_isolation_check.cpp (written, not run) per FR-002 (partial)
