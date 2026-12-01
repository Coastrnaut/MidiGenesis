# Tasks: MG-392 Shared presentation model

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/presentation-contract.md](contracts/presentation-contract.md)
**Tests**: required (constitution V, test-first). Red phase recorded before implementation.

## Phase 1: Setup

- [X] T001 Add `shell` to `MG_CORE_MODULES` in src/CMakeLists.txt and create include/midigenesis/shell/ and src/shell/
- [X] T002 Create tests/shell.cmake (core check registration; included from tests/CMakeLists.txt in every preset)

## Phase 2: Foundational (tests first)

- [X] T003 Write tests/core_standalone/shell_presentation_check.cpp against the contract (enum tables, publish rules, five-view randomized oracle >= 2,000 steps, view-state isolation, dispatcher refusal table 5 kinds x 5 sources, log bound 256, duplicate/empty ids, self-unsubscribing listener); register `core.shell_presentation` in tests/shell.cmake
- [X] T004 Declare headers include/midigenesis/shell/presentation.h and include/midigenesis/shell/commands.h (stub sources) and record the failing run in .autonomy/evidence/MG-392/red-phase.log

## Phase 3: User Story 1 - every workspace reads the same revision (P1)

**Independent test**: `core.shell_presentation` five-view oracle.

- [X] T005 [US1] Implement `PresentationModel` publish/attach/detach/read/views/allViewsCurrent/staleViews and listeners in src/shell/presentation.cpp ("song never null after the first publish"; "serial advances only on a changed publish")
- [X] T006 [US1] Implement Workspace/Level tables and parsers in src/shell/presentation.cpp
- [X] T007 [US1] Write tests/gui/test_shell_presentation.cpp: classic MainWindow publishes the document token after edits, undo, redo; attached workspace (temporary folder) publishes the `w1-` token; five attached views read the same revision and song pointer as `document()->comp()`
- [X] T008 [US1] Implement src/gui/shell_presentation.{h,cpp} (`ShellPresentation` owning model and dispatcher; publish on `StudioDocument::changed` and at construction) and create it in src/gui/mainwindow.{h,cpp} `build()`

## Phase 4: User Story 2 - one command path (P1)

**Independent test**: dispatcher refusal table and studio undo/redo through menu and dispatcher.

- [X] T009 [US2] Implement `CommandDispatcher` in src/shell/commands.cpp (refusal order unknown, disabled, no_song, read_only, stale; log bounded to 256 newest)
- [X] T010 [US2] Register `actionUndo`/`actionRedo` commands in src/gui/mainwindow.cpp and route the menu actions through the dispatcher with source Menu or Shortcut; keys, texts and object names unchanged
- [X] T011 [US2] Extend tests/gui/test_shell_presentation.cpp: undo via action and via dispatcher give identical songs; log records sources; disabled undo on empty history changes nothing

## Phase 5: User Story 3 - shared view state (P2)

- [X] T012 [US3] Implement workspace/level view state with separate listeners in src/shell/presentation.cpp (covered by T003 oracle)

## Phase 6: Polish

- [X] T013 [P] Research note docs/round3/research/shared-presentation-model.md; sources S670, S671 in docs/research/sources.json, docs/research/source-register.md, docs/round3/research/research-review.md; run `python -I scripts/research_check.py`
- [X] T014 Mark test_shell_presentation RUN_SERIAL in tests/shell.cmake (starts the studio window)
- [X] T015 Release build, targeted ctest (core.shell_presentation, test_shell_presentation, test_studio, test_keyboard_action_map), Qt-free core build and core ctest; logs in .autonomy/evidence/MG-392/

## Dependencies

T001-T002 -> T003-T004 (red) -> US1 (T005-T008) -> US2 (T009-T011) -> US3 (T012) -> Polish. US2 depends on the model
from US1. T013 is parallel with any implementation task.

## Implementation strategy

MVP = US1 (consistent revision across workspaces). US2 adds the single command path; US3 is consumed by MG-393.
