# Tasks: MG-538 Shortcut help

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/keyboard-reference.md](contracts/keyboard-reference.md)
**Tests**: required (test-first). Optional real validation (a person using F1 with Narrator) is MG-540.

## Phase 1: Setup

- [X] T001 Write tests/gui/test_shortcut_help.cpp (rows vs live map with native text; roll rows vs keyboard.md; search and count; remap and clear update rows and tooltips; German translation shows "Strg"; F1 opens the non-modal reference) and mark it RUN_SERIAL in tests/CMakeLists.txt
- [X] T002 Red phase: build `test_shortcut_help` before `shortcut_help.h` exists; save .autonomy/evidence/MG-538/red-phase.log

## Phase 2: User Story 1 - Look up a key (P1)

- [X] T003 [US1] Add src/gui/shortcut_help.h/.cpp: KeyReferenceRow, fixedKeyRows, keyReferenceRows, matchesQuery, KeyboardReferenceDialog (search, table, count, refresh on bindingsChanged)
- [X] T004 [US1] MainWindow: Help > &Keyboard reference (`actionKeyboardReference`, F1), non-modal dialog, `keyboardReference()` accessor

## Phase 3: User Stories 2 and 3 - Follow changes, locale (P1/P2)

- [X] T005 [US2] applyShortcutHints in src/gui/shortcut_help.cpp; MainWindow applies it after the keymap loads and on bindingsChanged
- [X] T006 [US3] Native text for every live key (QKeySequence::NativeText)

## Phase 4: Polish

- [X] T007 [P] docs/round3/ux/keyboard.md row and paragraph; capability map rows; MG-302 inventory regenerated
- [X] T008 [P] docs/round3/research/mg-538-shortcut-help.md; source S715
- [X] T009 Release build; ctest test_shortcut_help, test_keyboard_action_map, test_accessible_naming, test_focus_traversal, test_studio, ux.*; logs in .autonomy/evidence/MG-538/

## Requirement map

| Requirement | Tasks |
|---|---|
| FR-001, FR-003 | T001, T003, T004 |
| FR-002 | T001, T003, T006 |
| FR-004 | T001, T005 |
| FR-005 | T001, T003 |
| NFR-001, NFR-002 | T007, T009 |
