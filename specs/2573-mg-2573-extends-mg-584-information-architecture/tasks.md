# Tasks: Work state kept across a panel switch (MG-2573)

**Input**: plan.md, spec.md, data-model.md, contracts/

## Phase 1: User Story 1 - Switching panels while the song loops loses nothing (P1)

- [X] T001 [US1] Offscreen slot `switchingKeepsLoopSelectionAndUnsavedValues` (playing loop, selected notes and track, unapplied values; six switches of three kinds; then stopped) in tests/gui/test_panels_tab.cpp, registered as `backlog.r8_300.ac01` in tests/qt/CMakeLists.txt
- [X] T002 [US1] Fix each lost value the test finds in src/gui/studio_shell.cpp or src/gui/panels_tab.cpp; record "none" in tasks.md when there is none. Result: none; the test found no lost value

## Phase 2: Polish

- [X] T003 Build; run the test and test_panels_tab

## Dependencies

T001 -> T002 -> T003. One story; the MVP is the whole feature.
