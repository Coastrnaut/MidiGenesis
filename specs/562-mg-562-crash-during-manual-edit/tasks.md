# Tasks: MG-562 Crash during manual edit

**Input**: specs/562-mg-562-crash-during-manual-edit/ (spec, plan, research, data-model, contracts, quickstart)
**Tests**: requested (test-first; red log before the helper exists). Reuses the MG-558 harness.

## Phase 1: Setup

- [X] T001 Register `fault_edit_child` (links mg_gui, Qt6::Widgets) and `test_crash_during_manual_edit` in tests/fault_injection.cmake (MG_FAULT_EDIT_CHILD, RUN_SERIAL, TIMEOUT 900)
- [X] T002 [P] Research note docs/round3/research/mg-562-crash-during-manual-edit.md (S910, S912, reused S641 autosave)

## Phase 2: User Story 1 - acknowledged edits recovered (P1)

- [X] T003 [US1] Slots `acknowledgedEdit`, `afterMaximumDelay` in tests/fault/test_crash_during_manual_edit.cpp (written first; red log .autonomy/evidence/MG-562/red.txt with a stub helper)
- [X] T004 [US1] Helper tests/fault/fault_edit_child.cpp (drag | debounce | debounce-elapsed | acked | count | commit <k> <phase>), studio document through its public API only

## Phase 3: User Story 2 - bounded, visible transient loss (P1)

- [X] T005 [US2] Slots `duringDrag` (preview shown, not pending, badge saved) and `duringDebounce` (pending, badge "Unsaved changes", bound 2000 ms)

## Phase 4: User Story 3 - all or nothing inside the save (P1)

- [X] T006 [US3] Slot `everyCommitStatement`: dry run, kill before/after each statement; A or C, C exactly after COMMIT ran

## Phase 5: User Story 4 - sensitivity (P2)

- [X] T007 [US4] Slot `sensitivity`: lost acknowledged edit, duplicated version, changed lock reported

## Phase 6: Polish

- [X] T008 Build Release (-j 6), run the five fault suites; logs and .autonomy/evidence/MG-562/evidence.log; research_check, governance/docs

## Dependencies

Setup -> US1 -> US2 -> US3 -> US4 -> Polish. MVP = US1.
