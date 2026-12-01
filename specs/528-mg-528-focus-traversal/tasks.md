# Tasks: MG-528 Focus traversal

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/focus.md, quickstart.md
**Tests**: requested (test-first). A red-phase log is recorded before implementation.

## Phase 1: Setup

- [X] T001 Record the source revision and the baseline focus behaviour in .autonomy/evidence/MG-528/README.md

## Phase 2: Foundational (test first)

- [X] T002 Write tests/gui/test_focus_traversal.cpp: a trap scan over the window (each tabbed dock raised in turn) and over the three dialogs, the Tab-cycle region order, F6/Shift+F6, focus-outline renders, no context change, and the keyboard.md region table compared with the live regions. Register it RUN_SERIAL in tests/CMakeLists.txt.
- [X] T003 Build the test before src/gui/focus_traversal.h exists and save .autonomy/evidence/MG-528/red-phase-build.log
- [X] T004 Implement FocusRegion, FocusNavigator (regions, tabSequence, focusNextPrev, focusRegion, regionOf, normalizeTabKeys, polish filter) in src/gui/focus_traversal.h and src/gui/focus_traversal.cpp. Include a region only when it is "visible, docked (not floating) and in front of its tab group".

## Phase 3: User Story 1 - Never get stuck (P1)

- [X] T005 [US1] Normalize Tab keys for the window (navigator constructor plus the polish filter) and in the CompositionWizard and ExtensionsDialog constructors in src/gui/panels.cpp

## Phase 4: User Story 2 - Logical order and pane jumping (P1)

- [X] T006 [US2] Override MainWindow::focusNextPrevChild to delegate to the navigator, install the navigator, and add View > Next panel (F6, actionNextPanel) and Previous panel (Shift+F6, actionPreviousPanel) in src/gui/mainwindow.cpp and src/gui/mainwindow.h
- [X] T007 [US2] Let a reserved key be assigned back to the command whose default it is in src/gui/keymap.cpp, and add a test in tests/gui/test_keyboard_action_map.cpp

## Phase 5: User Story 3 - Always see where focus is (P2)

- [X] T008 [US3] Paint a 2 px QPalette::Highlight outline while focused, and repaint on focus in and out, in src/gui/editors.cpp and src/gui/editors.h

## Phase 6: Polish

- [X] T009 [P] Add the focus order section and the two new View commands to docs/round3/ux/keyboard.md
- [X] T010 Regenerate docs/round3/ux/inventory.*, and add capability rows for actionNextPanel and actionPreviousPanel in docs/round3/ux/capability-map.md
- [X] T011 [P] Add sources S494 and S495 and the research note docs/round3/research/focus-traversal.md, then run research_check
- [X] T012 Run the Release build, the targeted ctest (focus, keymap, studio, all GUI suites, ux/design/research/governance/docs/policy) and the Qt-free core build and tests, with logs in .autonomy/evidence/MG-528/

## Dependencies

T002 and T003 come before T004. T004 comes before T005 and T006. T010 comes after T006. T012 is last.

## Phase 7: Convergence

- [X] T013 Make actionNextPanel/actionPreviousPanel application-scoped so F6 works from a floating panel, activate the main window on a region jump (src/gui/mainwindow.cpp, src/gui/focus_traversal.cpp) and test it in tests/gui/test_focus_traversal.cpp per spec Edge Cases (partial)
- [X] T014 Assert in tests/gui/test_focus_traversal.cpp that the focused control has a non-empty visible region after each Tab move per US3/AC2 (partial)
