# Tasks: MIDI reader refusals and the Enter key have tests

**Input**: design documents in `specs/3525-mg-3525-reader-enter-tests/`

**Tests**: written and compiled, not run; every run is deferred to the final test run.

## Phase 1: User Story 1 (P1)

- [X] T001 [US1] Write the case refusals in tests/core_standalone/song_open_check.cpp and register backlog.mg_3525.ac01_reader_refuses_each_limit in tests/workspace_import.cmake (FR-001)

## Phase 2: User Story 2 (P1)

- [X] T002 [US2] Call enterActivates on macOS in src/gui/instrument_browser.cpp, src/gui/panels_tab.cpp, src/gui/start_screen.cpp and src/gui/settings_window.cpp (FR-002, FR-004)
- [X] T003 [US2] Write tests/gui/test_enter_key.cpp with the four lists and the planted list and register backlog.mg_3525.ac02_enter_in_lists in tests/qt/CMakeLists.txt (FR-002, FR-003)

## Phase 3: Checks

- [X] T004 Compile the touched libraries and tests on Windows, warnings as errors
- [X] T005 Run the tests, and compile on macOS (macOS confirmed 2026-12-18 14:38 EST: the four Q_OS_MACOS enterActivates sites compile and the GUI tests pass on b236fb7b9; docs/lab/macos.md at 4e9973719a on platform/macos-arm64)

## Dependencies

T002 before T003; T001 is independent.
