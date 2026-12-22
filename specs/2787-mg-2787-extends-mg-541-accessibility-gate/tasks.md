# Tasks: MG-2787 Extends MG-541 Accessibility gate

**Input**: specs/2787-mg-2787-extends-mg-541-accessibility-gate/ (plan, spec, research, data-model, contracts)
**Tests**: requested by the ledger (backlog.r8_514.ac01..ac03, ac04 for the residual, each with a planted variant).

## Phase 1: Setup

- [X] T001 Create tests/accessibility_gate_ext.cmake and include it from tests/CMakeLists.txt next to the other core check includes

## Phase 2: Foundational

- [X] T002 Declare TabStop, UiaElement, A11yFinding, readingOrderUpMoves and uiaRuleFindings per contracts/a11y-rules.md in include/midigenesis/shell/a11y_rules.h and implement them in src/shell/a11y_rules.cpp (rules uia.bounds_empty, uia.bounds_outside_parent with 1 px tolerance and clipsChildren exemption, uia.name_whitespace, uia.name_length over 512; help-equals-name dropped, see spec Clarifications)

## Phase 3: User Story 1 - canvas text contrast (P1)

**Independent test**: backlog.r8_514.ac01, backlog.r8_514.ac01_planted.

- [X] T003 [US1] Declare CanvasTextRow, kCanvasTextMinContrast and canvasTextContrast in include/midigenesis/pianoroll/canvas_contrast.h; implement in src/pianoroll/canvas_contrast.cpp (ink = batch style fill; under = rectangles covering anchor + (1,1) in paint order, composited with blendOver from an opaque start)
- [X] T004 [US1] Write tests/core_standalone/a11y_gate_ext_check.cpp modes ac01 (labelled multi-track scene with context, active and selected notes, makeRenderTheme in light, dark, high-contrast; every text measured, all >= 4.5; a planted low-contrast text reported with its ratio) and ac01-planted (the passed state yields no canvas rows and misses the planted text), plus modes rules (readingOrderUpMoves and the 5 uia rules on planted trees) registered in tests/accessibility_gate_ext.cmake with pass patterns

## Phase 4: User Story 2 - panel reading order (P1)

**Independent test**: backlog.r8_514.ac02, backlog.r8_514.ac02_planted.

- [X] T005 [US2] Add tests/gui/test_accessibility_gate_ext.cpp slots panelReadingOrder (every dock of the Studio 2.0 shell, each raised after each workspace page is shown; Tab cycle inside the panel; readingOrderUpMoves > 1 is a finding; 0 findings; panel count printed) and panelReadingOrderPlanted (a planted panel with a zig-zag Tab order is reported; the dialog-only passed rule misses it)
- [X] T006 [US2] Fix every panel the scan reports (Tab order in the panel's source under src/gui/), named in this task when found. Found: dockTracks (pages 1, 2), dockEnergyCurve, trackMixerDock (help button after the content, 2 upward moves). Fixed once for all panels in src/gui/panel_help.cpp/.h (PanelScrollArea::scheduleReadingOrder reorders the Tab stops top down when they move upward more than once, header first; rerun for controls added later from src/gui/focus_traversal.cpp Polish); F6 still lands on the panel's first own control (focus_traversal.cpp focusRegion skips the help header)

## Phase 5: User Story 3 - bridge rules (P2)

**Independent test**: backlog.r8_514.ac03, backlog.r8_514.ac03_planted.

- [X] T007 [US3] Add slots uiaBridgeRules (snapshot of the QAccessible tree of the Studio 2.0 window per workspace page: role, name, description, visibility, rect, parent, viewport clipping; 0 uiaRuleFindings; element count printed) and uiaBridgeRulesPlanted (planted widgets per rule reported; the passed state with no bridge rules misses them) in tests/gui/test_accessibility_gate_ext.cpp
- [X] T008 [US3] Fix every element the scan reports (names, descriptions, geometry in src/gui/), named in this task when found. Found and fixed: names over 512 characters on studioCost (src/gui/provider_studio.cpp), qualityPlaying (src/gui/panels.cpp) and the wbTools description cells (src/gui/composer_workbench.cpp), via capLabelName in src/gui/accessible_naming.cpp/.h (label.hidden accepts a capped long label). Not product faults: Qt-owned table corner buttons and dock-area tab bars (counted, listed as Qt bridge exceptions); scrolled-out tabs (tab bars are clipping parents); floating docks (own windows); shown widgets with no visible region (offscreen)

## Phase 6: User Story 4 - refused prompt recovery (P2)

**Independent test**: backlog.r8_514.ac04, backlog.r8_514.ac04_planted.

- [X] T009 [US4] Add slots promptRecovery (Compose page description with text; refusals with two different texts; text unchanged, focus in the description, Tab goes to the control that followed it) and promptRecoveryPlanted (a recovery that clears the text or drops focus fails the same oracle) in tests/gui/test_accessibility_gate_ext.cpp
- [X] T010 [US4] Fix the Compose page refusal path in src/gui/simple_compose_page.cpp if the scan finds focus or text lost. Found: focus stayed on the Brief button after brief.no_song; fixed: the description gets the focus back after the brief.no_song and ai.verb.no_song refusals

## Phase 7: Polish

- [X] T011 Register backlog.r8_514.ac02..ac04 and _planted in tests/qt/CMakeLists.txt (offscreen, TIMEOUT 600); add dropped-list rows for the core tests to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T012 Reconfigure, build mg_core_tests and mg_studio_tests through the token, run `^backlog\.r8_514\.`, test_accessibility_gate, test_round4_accessibility_gate, test_accessible_naming and governance interface_index, r6_test_honesty, gate_core_step_dropped_list; name any golden changed

## Dependencies

T001 -> T002 -> T003 -> T004; T005..T010 need T002; T011 after T004..T009; T012 last.

## Implementation strategy

MVP: US1 (core, no Qt). Then US2, US3, US4 in the shared Qt test.
