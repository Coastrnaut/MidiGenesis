# Tasks: Undo and history actions have distinct names (MG-3815)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/history-actions.md, quickstart.md

## Phase 1: Setup

- [x] T001 Register `backlog.cap_0614.ac04_show_history_action_distinctly` for tests/gui/test_history_action_names.cpp in tests/qt/CMakeLists.txt (offscreen, RESOURCE_LOCK qt-offscreen, TIMEOUT 300)

## Phase 2: User Story 1 - Tell the two actions apart (P1)

**Goal**: FR-001..FR-003, FR-006, SC-001. **Independent test**: `backlog.cap_0614.ac04_show_history_action_distinctly`, first part.

- [x] T002 [US1] Write tests/gui/test_history_action_names.cpp, first part: the five history actions of the Edit menu share no name and no keys, Ctrl+Alt+R belongs to no other command, the three descriptions of contracts/history-actions.md differ, and the command palette and the keyboard reference have separate rows for Undo and Restore version
- [x] T003 [US1] Give Restore version the keys Ctrl+Alt+R, and Undo, Redo and Restore version their descriptions (status bar and tooltip), in src/gui/mainwindow.cpp
- [x] T004 [P] [US1] Enter the keys in resources/ux/ia-catalogue.json, tools/repo_check/data/ux/ (capability map, keyboard table, inventory) and docs/guides/professional.md

## Phase 3: User Story 2 - Both bring the previous version back (P1)

**Goal**: FR-004, FR-005, SC-002, SC-003. **Independent test**: same test, second part.

- [x] T005 [US2] Extend tests/gui/test_history_action_names.cpp: after two edits, Undo by its keys and Restore version by its keys (version before the last edit chosen in the list, Yes) both give the content of that version; each adds one version, named "undo" and "restore ..."; every earlier version is still there; Redo is available after Undo; choosing No changes nothing

## Phase 4: Polish

- [X] T006 Build and run the quickstart regex of specs/3815-mg-3815-history-action-names/quickstart.md
- [X] T007 Fail check: without the keys of T003 the test fails; record it in specs/3815-mg-3815-history-action-names/quickstart.md
- [X] T008 Run the ux checks of `mg_repo_check` and `^governance\.(interface_index|r6_test_honesty)$`; regenerate the tests/resources/generated files they name (2026-12-21: interface_index 0 defects, inventory, catalogue and panel checks pass; r6_test_honesty and ux.capability_map fail only for names already on main: backlog.cap_0039.ac03/ac04 and studioBatchSend/studioBatchCollect)

## Dependencies

T001 -> T002 -> T003 -> T005 -> T006 -> T007 -> T008; T004 after T003's keys are fixed.

## Parallel example

T004 (data and guide) can be done while T005 (test) is written.

## Implementation strategy

MVP is US1; US2 needs no new product code beyond the keys and proves the restored music.
