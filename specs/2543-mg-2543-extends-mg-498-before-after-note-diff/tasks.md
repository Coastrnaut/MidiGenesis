# Tasks: Pipeline report names dropped additions outside the applied region (MG-2543)

**Input**: design documents in `specs/2543-mg-2543-extends-mg-498-before-after-note-diff/`
**Tests**: requested by the ledger (backlog.r8_270.ac01), so test tasks are included.

## Phase 1: Setup

- [X] T001 Confirm the slot is configured (`cmake --preset windows-msvc-ninja` after the CMake test edit) and no QUIET file is present (`.claude/worktrees/build-tokens/QUIET`)

## Phase 2: Foundational

- [X] T002 Add `struct DroppedAddition { Tick start; int pitch; bool after; }` and the fields `droppedNotes`, `layerNotes`, `layerEnd`, `writtenEnd`, `regionStart`, `regionEnd` to `ApplyOutputReport` in include/midigenesis/generators/pipeline.h ("added + dropped == layerNotes; writtenEnd <= regionEnd", data-model.md)

## Phase 3: User Story 1 - See which additions were dropped (P1) MVP

**Goal**: every dropped addition is named with position, pitch and side; lengths and a warning line are reported.
**Independent test**: the planted sequence fixture names 8 of 8 dropped notes (backlog.r8_270.ac01).

- [X] T003 [US1] Fill the new fields inside the existing loop of `applyPipeline` in src/generators/pipeline.cpp without changing what is written
- [X] T004 [US1] Add `std::string applyReportText(const ApplyOutputReport&, const TimeMap&)` per contracts/pipeline-apply-report.md (length line, at most 32 dropped lines in layer note order, remainder line, warning when layerNotes > 0 and added == 0) in include/midigenesis/generators/pipeline.h and src/generators/pipeline.cpp
- [X] T005 [US1] Print `applyReportText` after each `output ...` line in `cmdPipeline` in src/cli/main.cpp
- [X] T006 [P] [US1] Write tests/unit/test_pipeline_dropped_additions.cpp: planted sequence fixture (all repetitions after the region), notes before the region, clipping, empty/none-written warning, 32-line cap
- [X] T007 [US1] Register `backlog.r8_270.ac01` (mg_qt_tests test_pipeline_dropped_additions sequenceAdditionsNamed) in tests/qt/CMakeLists.txt

## Phase 4: User Story 2 - Unchanged results and lines (P2)

**Independent test**: written notes and counts with and without the feature are identical.

- [X] T008 [US2] In tests/unit/test_pipeline_dropped_additions.cpp assert the written track notes and `removed/added/dropped/clipped` equal a reference computed with the documented region rule, and that a no-drop pipeline yields only the length line

## Phase 5: Polish

- [X] T009 [P] Document the new report lines in docs/guides/engines.md (generator pipelines CLI paragraph)
- [X] T010 Build `test_pipeline_dropped_additions midigenesis` through the build token and run `ctest -R "^(backlog\.r8_270\.ac01|test_pipeline_dropped_additions|core\.pipeline|cli\.pipeline)"` through the test token

## Dependencies

T002 -> T003 -> T004 -> T005; T006/T007 after T004; T008 after T006; T010 last. US2 depends on US1's code only.

## Parallel examples

T006 (test file) and T009 (docs) can be written beside T005.

## Implementation strategy

MVP is US1 (T002-T007); US2 is a guard in the same test file.
