# Tasks: What uses storage in a large history (MG-3813)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/storage-use.md, quickstart.md

## Phase 1: Setup

- [x] T001 Register the test source tests/gui/test_storage_use.cpp and `backlog.cap_0614.ac02_show_storage_use_large_history` in tests/qt/CMakeLists.txt (offscreen, RESOURCE_LOCK qt-offscreen, TIMEOUT 300)

## Phase 2: Foundational (core ranking)

- [x] T002 Add `StorageConsumer`, `storageConsumers` ("bytes descending, then kind name; sums to `totalBytes`"; any other kind "Other content") and `largestVersions` ("addedBytes > 0, descending, then newer first, at most n") to include/midigenesis/workspace/storage_budget.h and src/workspace/storage_budget.cpp

## Phase 3: User Story 1 - See what takes the space (P1)

**Goal**: FR-001..FR-003, FR-006. **Independent test**: `backlog.cap_0614.ac02_show_storage_use_large_history`.

- [x] T003 [US1] Add `refreshBackups` (reads the backup folder only) to src/gui/document.h and src/gui/document.cpp
- [x] T004 [US1] Add the read-only list `storageUse` with the lines of contracts/storage-use.md to src/gui/storage_dialog.h and src/gui/storage_dialog.cpp; shares with one decimal; in the tab order with an accessible name (FR-007); drop the "By kind" and "Latest version added" lines it replaces
- [x] T005 [P] [US1] Write tests/gui/test_storage_use.cpp: 1,005 edits, one backup; every kind listed largest first, bytes add up to the stored total, five versions named, file and backup sizes shown, stored content and versions unchanged, opened in under 5 s; ties, an unknown kind and a new song in a pure case; unreadable backup copies said

## Phase 4: User Story 2 - Know that removal is permanent (P1)

**Goal**: FR-004, FR-005. **Independent test**: same test, second part.

- [x] T006 [US2] Add the statement `storagePermanent` above the candidates (in the tab order, accessible name, FR-007) and the wording of the preview result, button and status per contracts/storage-use.md in src/gui/storage_dialog.cpp
- [x] T007 [US2] Extend tests/gui/test_storage_use.cpp: statement visible before any choice, preview result says it cannot be undone, no control or text offers an undo, Undo after a removal does not bring the candidate back

## Phase 5: Polish

- [X] T008 Build `mg_studio_tests` and run the quickstart regex plus `test_accessibility_review`, `test_contrast_audit` and `gui.` users of the window
- [X] T009 Fail check: with the list and the statement left out of src/gui/storage_dialog.cpp the test fails; record it in specs/3813-mg-3813-history-storage-use/quickstart.md
- [X] T010 Run `^governance\.(interface_index|r6_test_honesty)$` and the ux checks of `mg_repo_check`; regenerate tests/resources/generated files they name (2026-12-21: interface_index 0 defects, inventory, catalogue and panel checks pass; r6_test_honesty and ux.capability_map fail only for names already on main: backlog.cap_0039.ac03/ac04 and studioBatchSend/studioBatchCollect)

## Dependencies

T001 -> T005; T002 -> T004; T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010.

## Parallel example

T005 (test file) can be written while T004 (window) is written.

## Implementation strategy

MVP is US1; US2 adds wording to the same window and completes the acceptance.
