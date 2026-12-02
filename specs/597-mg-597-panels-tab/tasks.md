# Tasks: Panels tab (MG-597)

**Input**: spec.md, plan.md, data-model.md, contracts/panels-tab-api.md, research.md, quickstart.md
**Tests**: required (test-first; red log in .autonomy/evidence/MG-597/).

## Phase 1: Setup

- [X] T001 Confirm the seam headers from MG-596 (src/gui/panels_tab.h, StudioShell top-tab declarations in src/gui/studio_shell.h) and remove the unused `kOpenPanelSettingKey` from include/midigenesis/shell/pages.h (nothing is stored, Clarifications)

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/gui/test_panels_tab.cpp: topTabsAndKey, everyCataloguedPanelAnchored, openMovesContentAndKeepsState, openFromPageMovesBack, tabAnchorSelectsItsTab, switchingKeepsSongSelectionTransport, studioDocksComeBack, resetLayoutReturnsPanels, anchorSeam, classicHasNoTopTabs
- [X] T003 Build with the MG-596 stub showTopTab and record the red run in .autonomy/evidence/MG-597/red-phase.txt

## Phase 3: User Story 1 - Find any panel (P1)

- [X] T004 [US1] Implement PanelsTab UI and catalogue anchors in src/gui/panels_tab.cpp (tree of 8 groups, purpose tooltips/accessible descriptions, title/purpose/help labels)
- [X] T005 [US1] Top-level tab bar `studioPanelsTabs` in the header row and `topStack_` (workspacePages | panelsTab) in src/gui/studio_shell.cpp

## Phase 4: User Story 2 - Open a panel there (P1)

- [X] T006 [US2] Move semantics (open/returnToPage/returnAll, placeholder with Show here, tab selection by mgTab/roleView) in src/gui/panels_tab.cpp
- [X] T007 [US2] Show commands from the page return the panel: hook in MainWindow::showPanel and the MG-399 redirect (src/gui/mainwindow.cpp, src/gui/studio_shell.cpp); showOnPageRequested switches to Studio and the page that shows the dock

## Phase 5: User Story 3 - Switching changes no music (P1)

- [X] T008 [US3] showTopTab/toggleTopTab: hide and record Studio docks, restore them, hide page tabs, suspend fitToWindow/applyLayout while Panels is in front (src/gui/studio_shell.cpp)

## Phase 6: User Story 4 - Keyboard and reset (P2)

- [X] T009 [US4] Command `actionSwitchStudioPanels` (dispatcher, View menu action, Ctrl+Tab, window shortcut, status tip) and page keys from Panels return to Studio (src/gui/studio_shell.cpp)
- [X] T010 [US4] resetLayout and ~StudioShell call returnAll; Studio tab in front after reset (src/gui/studio_shell.cpp)

## Phase 7: Polish

- [X] T011 [P] Catalogue: area:studioPanelsTabs current/reachable, `built_features` += MG-597, re-render (docs/round4/ux/ia-catalogue.json/.md)
- [X] T012 [P] docs/round3/ux/keyboard.md row for actionSwitchStudioPanels and Panels tab paragraph; capability rows (docs/round3/ux/capability-map.md); IA doc status; shell-parity differences
- [X] T013 Run test_panels_tab, test_studio_pages, shell suites, keyboard map/journey, accessibility gate, parity, ux/governance/docs; core-only Release build and core.shell_*; logs in .autonomy/evidence/MG-597/
- [X] T014 Scoped commit for MG-597

## Dependencies

T001 -> T002/T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011/T012 -> T013 -> T014.

## Requirement map

FR-001 T005/T009; FR-002 T009; FR-003 T004; FR-004 T006; FR-005 T007; FR-006 T008; FR-007 T008; FR-008 T009;
FR-009 T010; FR-010 T006; FR-011 T002; FR-012 T011/T012.
