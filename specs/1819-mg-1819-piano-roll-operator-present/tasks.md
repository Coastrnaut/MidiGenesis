# Tasks: The piano roll's guide and drum keys appear in the keyboard lists

**Input**: design documents in `specs/1819-mg-1819-piano-roll-operator-present/`

**Tests**: written and compiled, not run; every run is deferred to the final test run.

## Phase 1: User Story 1 (P1)

- [X] T001 [US1] Add the three rows to fixedKeyRows in src/gui/shortcut_help.cpp (FR-001, FR-003)
- [X] T002 [US1] Add the same three rows to the "Layered piano roll" table of docs/lab/engineering/rounds/round3/ux/keyboard.md (FR-003)
- [X] T003 [US1] Append the fixed rows, read-only, to the Keyboard shortcuts dialog in src/gui/keymap.cpp; Assign and Clear on them say the key is fixed (FR-002, FR-006)
- [X] T004 [US1] Write slot rollKeysListed in tests/gui/test_keyboard_action_map.cpp and update shortcutsDialog's row count; set rollRowsMatchKeyboardDoc in tests/gui/test_shortcut_help.cpp to 15 rows (FR-005)
- [X] T005 [US1] Register gui.keymap_lists_roll_keys in tests/qt/CMakeLists.txt with a row in tests/test-audit.tsv
- [X] T006 Compile mg_gui, test_keyboard_action_map and test_shortcut_help, warnings as errors
- [x] T007 Run the tests (run deferred to the final test run) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

T001 before T003 (the dialog reads the list). T004 after T001-T003.
