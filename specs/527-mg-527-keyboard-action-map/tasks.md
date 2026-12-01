# Tasks: MG-527 Keyboard action map

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/keymap.md, quickstart.md
**Tests**: requested (test-first, constitution V). Red-phase log before implementation.

## Phase 1: Setup

- [X] T001 Record the source revision and baseline inventory gaps in .autonomy/evidence/MG-527/README.md

## Phase 2: Foundational (test first)

- [X] T002 Write tests/gui/test_keyboard_action_map.cpp: synthetic conflict analysis (4 kinds, different panels allowed, reserved keys), window-level tests (0 default conflicts, all critical reachable, panels reopen with focus, persistence, corrupt settings, refusals, doc table), and register it RUN_SERIAL in tests/CMakeLists.txt
- [X] T003 Build the new test before src/gui/keymap.h exists and save the failing build as .autonomy/evidence/MG-527/red-phase-build.log
- [X] T004 Implement KeyBinding, AccessKey, KeyConflict, findConflicts, scopesOverlap, isReservedKey in src/gui/keymap.h and src/gui/keymap.cpp ("no two bindings with the same non-empty key in overlapping scopes")

## Phase 3: User Story 1 - Reach every critical command from the keyboard (P1)

**Independent test**: every critical command has a keyboard path; every panel reopens from View > Panels with focus inside.

- [X] T005 [US1] Give every menu command an access key, rename Transport to "Tra&nsport", add Ctrl+Q to Quit in src/gui/mainwindow.cpp
- [X] T006 [US1] Add View > Panels submenu with 12 show/raise/focus commands (actionShowTracks .. actionShowLibrary) in src/gui/mainwindow.cpp
- [X] T007 [US1] Activate the track on Enter (activated signal) in TrackPanel in src/gui/editors.cpp
- [X] T008 [US1] Implement KeyActionMap discovery, accessPath and keyboardPath, unreachableCritical in src/gui/keymap.cpp; own it in MainWindow (keyActionMap())

## Phase 4: User Story 2 - Detect and prevent conflicts (P1)

**Independent test**: default bindings report zero conflicts; planted conflicts are reported.

- [X] T009 [US2] Move Generators export from Alt+E to Alt+X and add mgKeyId properties to its shortcuts in src/gui/generator_browser.cpp; update tests/gui/test_generator_browser.cpp if it names Alt+E
- [X] T010 [US2] KeyActionMap::conflicts() over discovered bindings and access keys in src/gui/keymap.cpp

## Phase 5: User Story 3 - Edit bindings safely (P2)

**Independent test**: assign/clear/reset, refusals, persistence across windows, corrupt data skipped.

- [X] T011 [US3] Implement assign/clear/resetAll/load/save (group `keymap/`, PortableText, overrides only) in src/gui/keymap.cpp
- [X] T012 [US3] Implement KeyboardShortcutsDialog (keymapTable, keymapEditor, keymapAssign, keymapClear, keymapReset, keymapStatus) in src/gui/keymap.cpp
- [X] T013 [US3] Add Tools > Keyboard shortcuts (actionKeyboardShortcuts), load overrides at startup with skipped entries in the status bar, save on change in src/gui/mainwindow.cpp

## Phase 6: Polish and cross-cutting

- [X] T014 [P] Write the reference table docs/round3/ux/keyboard.md (id, command, scope, default key, keyboard path)
- [X] T015 [P] Make the inventory submenu-aware (oracle compares top-level menus; View submenus map dock commands) in scripts/ux_inventory.py; register the dialog-opening helper names in scripts/ux_gui_inventory.py if needed
- [X] T016 Regenerate docs/round3/ux/inventory.json and inventory.md; update docs/round3/ux/baseline-review.md references (Alt+E id) and add capability rows for new actions in docs/round3/ux/capability-map.md
- [X] T017 [P] Add sources S490+ (Windows keyboard guidance, Qt shortcut documentation) to docs/research/sources.json and docs/research/source-register.md; run python -I scripts/research_check.py
- [X] T018 Release build, targeted ctest (test_keyboard_action_map, test_studio, test_generator_browser, ux.*, governance/docs), Qt-free core build and core ctest; logs in .autonomy/evidence/MG-527/

## Dependencies

T002-T003 before T004; T004 before T008/T010; T005-T006 before T008; T011 before T012-T013; T016 after all code; T018 last.

## Implementation strategy

MVP is US1 + US2 (keyboard reachability and zero conflicts); US3 adds editing. One scoped commit for the feature after T018.

## Phase 7: Convergence

- [X] T019 Assert in tests/gui/test_keyboard_action_map.cpp that rebinding generators.export updates the Generators Export button text and description per plan: panel shortcuts (unrequested)
