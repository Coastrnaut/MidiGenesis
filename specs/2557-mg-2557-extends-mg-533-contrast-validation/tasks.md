# Tasks: MG-2557 Extends MG-533 Contrast validation

**Input**: specs/2557-mg-2557-extends-mg-533-contrast-validation/ (plan, spec, research, data-model, contracts, quickstart)
**Tests**: requested by the ledger (backlog.r8_284.ac01..ac05, each with a planted variant).

## Phase 1: Setup

- [X] T001 Create tests/gui/test_drawn_contrast.cpp with the studio2 window options, page loop helper and an `mg533Passes(window, theme)` helper (every `contrastAudit(w.palette(), theme)` row passes); slots declared per contracts/drawn-contrast.md

## Phase 2: Foundational

- [X] T002 Declare PixelGrid, DrawnLabel, IndicatorMeasure, TabMarkMeasure, dominantColour, drawnLabelContrast, indicatorContrast, currentTabMark in include/midigenesis/pianoroll/drawn_contrast.h and implement them in src/pianoroll/drawn_contrast.cpp ("grids of different size give pass false"; "a grid under 2 * inset + 2 in either direction returns measured false"; ratios unrounded; indicator pass when atTarget >= min(width, height); tab marked when faceRatio >= 3 or rowCoverage >= 0.6); Qt-free
- [X] T003 Add a QImage to PixelGrid converter and a `drawnText(QWidget*)` helper in tests/gui/test_drawn_contrast.cpp, plus a `measures` slot exercising the T002 functions on synthetic grids (pass and fail cases)

## Phase 3: User Story 1 - painted page text (P1)

**Independent test**: backlog.r8_284.ac01, backlog.r8_284.ac01_planted

- [X] T004 [US1] Slot paintedPages in tests/gui/test_drawn_contrast.cpp: each theme, each workspace page (shell::kWorkspaces), every shown, enabled text widget (QLabel with text, QAbstractButton with text, QLineEdit, QComboBox, QGroupBox) at least 10 x 10 px with a visible region measured; rows per page > 0; 0 below 4.5; disabled and too small counted
- [X] T005 [US1] Slot paintedPagesPlanted: a faint label (local palette) placed on a page is reported with its ratio while mg533Passes holds
- [X] T006 [US1] Fix every product widget paintedPages reports (presentation only, under src/gui/), named here when found. Found: none (621 text widgets over 5 pages x 3 themes, all >= 4.5:1)

## Phase 4: User Story 2 - focus and selection report (P1)

**Independent test**: backlog.r8_284.ac02, backlog.r8_284.ac02_planted

- [X] T007 [US2] Slot focusSelectionReport: each theme, a push button, a line edit, a list and a tab bar rendered without and with focus, and a list row unselected and selected; rows written to `contrast-capture-report.txt` in the temporary folder and printed with totals; 0 rows below 3:1
- [X] T008 [US2] Slot focusSelectionPlanted: a control whose focus changes nothing visible (focus frame suppressed by a style sheet) is reported while mg533Passes holds
- [X] T009 [US2] Fix any focus or selection indicator the report finds below 3:1 (src/gui/theme_palette.cpp or the widget), named here when found. Found: Fusion's keyboard focus cue on push buttons (light, 0 of 548 changed pixels at 3:1), lists and tab bars (every theme). Fixed: src/gui/focus_ring.h/.cpp, a 2 px highlight frame on the focused control while the window has seen keyboard navigation, installed in src/gui/mainwindow.cpp; selection already 5.53..16.77:1

## Phase 5: User Story 3 - tab bars and the AI composer dock (P1)

**Independent test**: backlog.r8_284.ac03..ac05 and their planted variants

- [X] T010 [US3] Slot tabBarLabels: both simulated system schemes x three themes, every shown QTabBar of the window (each tab made current in turn is not needed: labels measured in their own tab rect), 0 labels below 4.5
- [X] T011 [US3] Slots composerTabsApprovals (Approvals current: all labels >= 4.5, current tab marked) and composerTabsBrief (Brief current: every unselected label >= 4.5) on the composerTabs tab bar
- [X] T012 [US3] Slots tabBarLabelsPlanted (faint tab text colour), composerTabsUnmarkedPlanted (style sheet draws the current tab like the others) and composerTabsFaintPlanted (faint unselected tab text): each caught while mg533Passes holds
- [X] T013 [US3] Fix the tab bar faults the scans find (presentation only), named here when found. Found: the AI composer dock's current tab unmarked in the light theme (face 1.18:1, best row 9 %, both schemes), the 'none selected' capture. Fixed: src/gui/marked_tabs.h/.cpp (3 px highlight line on the current tab) for the composer and providers docks in src/gui/studio_shell.cpp. Labels: 156 measured over 36 bar renders, none below 4.5:1

## Phase 6: Polish

- [X] T014 Register backlog.r8_284.ac01..ac05 and _planted in tests/qt/CMakeLists.txt (offscreen, RESOURCE_LOCK qt-offscreen, TIMEOUT 600) and the glob's test_drawn_contrast with TIMEOUT 600; add honesty or dropped-list rows if the governance checks ask for them
- [X] T015 Reconfigure, build mg_studio_tests through the token, run `^backlog\.r8_284\.`, test_drawn_contrast, test_contrast_audit, governance interface_index and r6_test_honesty; name any golden changed. Ran 43 tests (backlog.r8_284.*, backlog.r8_514.*, test_drawn_contrast, test_contrast_audit, test_dpi_scaling*, test_composer_*, test_focus_traversal, test_keyboard_action_map, accessibility gates, naming, governance interface_index, r6_test_honesty, qt_free_core): 43 of 43 pass; no golden changed

## Dependencies

T001 -> T002 -> T003 -> US1, US2, US3 (independent, same test file, so sequential) -> T014 -> T015.

## Parallel example

T002 (core) and T001 (test skeleton) touch different files and can be written in parallel.

## Implementation strategy

MVP: T002 + US3 (the reported composer dock fault). Then US1 and US2.

## Phase 7: Convergence

- [X] T016 Print each tab skipped because it is scrolled out of its bar (bar and tab name) and the skipped count in tests/gui/test_drawn_contrast.cpp tabFailures per spec Edge Cases (scrolled-out tab counted as skipped with its name) (partial). Done: 83 scrolled-out tab renders named over a full run; 13 of 13 slots pass
