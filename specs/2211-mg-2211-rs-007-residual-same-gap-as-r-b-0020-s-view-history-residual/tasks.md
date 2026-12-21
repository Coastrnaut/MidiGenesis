# Tasks: Back and forward view history (MG-2211)

**Input**: plan.md, spec.md, data-model.md, contracts/

## Phase 1: User Story 1 - Go back to where I was looking, and forward again (P1)

- [X] T001 [US1] Rule check `view_history_check` (visit, back, forward, new view drops later ones, 50 places "at most 50", drift, clear) in tests/core_standalone/view_history_check.cpp, registered as `core.view_history` in tests/shell.cmake
- [X] T002 [US1] Offscreen window test (three views differing in track, bars and zoom; back twice, forward twice; end texts; song unchanged; follow scrolling; new song) in tests/gui/test_view_history.cpp, registered as `backlog.cap_0570.ac01_back_forward_view_history` in tests/qt/CMakeLists.txt
- [X] T003 [US1] `shell::ViewHistory` in include/midigenesis/shell/view_history.h and src/shell/view_history.cpp
- [X] T004 [US1] `followScrolling()` in src/gui/pianoroll_raster.h and src/gui/pianoroll_raster.cpp
- [X] T005 [US1] Actions `actionViewBack`, `actionViewForward`, rest timer, restore and clear in src/gui/studio_shell.h and src/gui/studio_shell.cpp

## Phase 2: Polish

- [X] T006 Inventory rows in tools/repo_check/data/ux/keyboard.md and tools/repo_check/data/ux/capability-map.md; regenerate the interface index when its check asks for it
- [X] T007 Build; run both tests, shell, palette, shortcut-help, keyboard-map, layered-roll and UX inventory tests

## Dependencies

T003, T004 -> T005 -> T001, T002 -> T006 -> T007. One story; the MVP is the whole feature.
