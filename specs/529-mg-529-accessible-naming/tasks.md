# Tasks: MG-529 Accessible naming

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/naming.md, quickstart.md
**Tests**: requested (test-first). A red-phase log is recorded before implementation.

## Phase 1: Setup

- [X] T001 Record the source revision and the baseline naming state in .autonomy/evidence/MG-529/README.md

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write tests/unit/test_track_naming.cpp covering colorWords for primary, light, dark and grey colours, patternName, and trackDescription with all 6 parts in order ("Track N, name, colour words, pattern, role, states").
- [X] T003 [P] Write tests/gui/test_accessible_naming.cpp covering:
  - planted defects for each rule
  - a window scan with each tabbed dock raised, plus 4 dialogs (wizard, extensions, shortcuts, consent), with 0 defects apart from listed exclusions, each of which must match
  - the live status label name
  - track-row descriptions and swatches, including after a theme change and after a mute
  
  Register it RUN_SERIAL in tests/CMakeLists.txt.
- [X] T004 Build both tests before naming.h and accessible_naming.h exist, and save .autonomy/evidence/MG-529/red-phase-build.log

## Phase 3: User Story 1 - Every control says what it does (P1)

- [X] T005 [US1] Implement spokenName, isActionable, namingDefects and NamingDefect in src/gui/accessible_naming.h and src/gui/accessible_naming.cpp, covering the plan's rule table
- [X] T006 [US1] Extend the accessibilitySmoke test in tests/gui/test_studio.cpp to assert that namingDefects is empty for the window, the wizard and the extensions dialog
- [X] T007 [US1] Fix the defects reported in editable src/gui files (names, duplicates, role words, toggles)

## Phase 4: User Story 2 - Statuses and track identity (P1)

- [X] T008 [US2] Implement colorWords, patternName and trackDescription in include/midigenesis/pianoroll/naming.h and src/pianoroll/naming.cpp (Qt-free)
- [X] T009 [US2] In src/gui/editors.cpp and editors.h, add the TrackPanel swatch (Qt::DecorationRole) and the description (Qt::AccessibleTextRole), plus setColorTheme. Call it from MainWindow::applyTheme in src/gui/mainwindow.cpp.
- [X] T010 [US2] For status labels in editable files, move each caption to the accessible description so the live text is the name: composer_session.cpp, composer_workbench.cpp, provider_studio.cpp, panels.cpp and the others the scan reports

## Phase 5: User Story 3 - Tables and dialogs (P2)

- [X] T011 [US3] Fix item views without names or headings, and dialogs without titles or names, as the scan reports them

## Phase 6: Polish

- [X] T012 [P] Record spoken_name in tests/tools/ux_inventory.cpp, add the gap controls_without_actionable_name in scripts/ux_inventory.py, update tests/scripts/test_ux_inventory.py if needed, and regenerate docs/round3/ux/inventory.*
- [X] T013 [P] Add sources S496 and S497, the research note docs/round3/research/accessible-naming.md, rows in the research-review inventory and a naming section in docs/round3/ux/keyboard.md. Run research_check and research_review_check.
- [X] T014 Run the Release build, the targeted ctest suite and the Qt-free core build and tests, saving the logs to .autonomy/evidence/MG-529/

## Dependencies

- T002, T003 and T004 come before T005 and T008.
- T005 comes before T006, T007, T010 and T011.
- T012 comes after T007, T010 and T011.
- T014 is last.

## Phase 7: Convergence

- [X] T015 Assert in tests/gui/test_accessible_naming.cpp that a track mute toggle exposes checkable and checked states through the accessibility interface per US1/AC3 (partial)
