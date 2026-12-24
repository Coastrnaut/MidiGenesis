---
description: "Task list for MG-2584 Extends MG-596 Main window layout redesign"
---

# Tasks: MG-2584 Extends MG-596 Main window layout redesign

**Input**: specs/2584-mg-2584-extends-mg-596-main-window-layout-redesign/ (spec.md, plan.md, research.md, data-model.md, contracts/studio-layout.md)
**Tests**: required (ledger tests `backlog.r8_311.ac01..ac05`); written first per story.

**Feature CTest regex**: `^(core\.shell_layout|core\.shell_levels|backlog\.r8_311\.ac0[1-5]|gui\.studio_pages\.(saved_layouts|compare_views_named)|gui\.menu_letters_free|test_studio_pages|test_panels_tab)$`

**Planted faults** (each must make its test fail):
- PF-1 (`backlog.r8_311.ac01`, `core.shell_layout`): Simple Arrange default without `instrumentBrowserDock` (MG-596 state).
- PF-2 (`backlog.r8_311.ac02`/`ac03`): non-current pages keep their normal size policy (the stack minimum stays at the largest page).
- PF-3 (`backlog.r8_311.ac04`): overflow disabled, so two corner buttons are forced to overlap at the minimum width.
- PF-4 (`backlog.r8_311.ac05`): TrackPanel header elide mode `Qt::ElideNone` (Mute cut to "Mu").
- PF-5 (`gui.studio_pages.saved_layouts`): saved layout key ignored on restart.
- PF-6 (`gui.studio_pages.compare_views_named`): one named tab id (for example `ranking`) mapped to a missing tab.

**Split**: Phases 3, 4 and 6 = **MG-2584a** (layout rules and checks); Phase 5 = **MG-2584b** (overflow and header elision).

## Phase 1: Setup

- [ ] T001 Read `defaultPanels` (src/shell/layout.cpp:56-80), `pages_` setup (src/gui/studio_shell.cpp:284-300), `buildEditPage` corner widget (src/gui/studio_shell.cpp:585-600), `resetLayout` (src/gui/studio_shell.cpp:1555) and `TrackPanel` (src/gui/editors.cpp:335-345); no code change

## Phase 2: Foundational

- [ ] T002 Add the test slot names to tests/gui/test_studio_pages.cpp as empty failing stubs and register `backlog.r8_311.ac01..ac05`, `gui.studio_pages.saved_layouts` and `gui.studio_pages.compare_views_named` (mg_studio_tests test_studio_pages <slot>, offscreen environment, TIMEOUT 300) in tests/qt/CMakeLists.txt

## Phase 3: User Story 1 - Simple Arrange shows the instrument browser (P1, 2584a) MVP

**Independent test**: `backlog.r8_311.ac01`, `core.shell_layout`

- [ ] T003 [P] [US1] Extend tests/core_standalone/shell_layout_check.cpp: `defaultPanels(Arrange, Simple)` == {"dockTracks", "instrumentPreviewDock", "instrumentBrowserDock"} and still a subset of Professional (PF-1)
- [ ] T004 [US1] Write slot `simpleArrangeBrowser` in tests/gui/test_studio_pages.cpp: Simple level, temp settings with no saved layout, Ctrl+3, `instrumentBrowserDock` visible; with a saved Arrange/Simple layout from before (browser hidden) it stays hidden; Professional unchanged
- [ ] T005 [US1] Add `instrumentBrowserDock` to the Arrange Simple branch of `defaultPanels` in src/shell/layout.cpp; leave `kLayoutVersion` at 596 (include/midigenesis/shell/layout.h)

## Phase 4: User Story 2 - Page in front sets the minimum (P1, 2584a)

**Independent test**: `backlog.r8_311.ac02`, `backlog.r8_311.ac03`

- [ ] T006 [US2] Write slots `pageMinimumFollowsFront` (ac02: for each of the four task pages Create, Edit, Arrange and Review (the page widgets in `workspacePages`), `workspacePages` minimumSizeHint equals the current page's within 1 px) and `hiddenPageKeepsState` (ac03: scroll position of the Create page survives a round trip through Edit) in tests/gui/test_studio_pages.cpp (PF-2)
- [ ] T007 [US2] On `pages_` currentChanged in src/gui/studio_shell.cpp set `QSizePolicy::Ignored` on non-current pages and restore `QSizePolicy::Preferred` on the current page, then `pages_->updateGeometry()`; apply once after the pages are built

## Phase 5: User Story 3 - No overlap, readable headers (P2, 2584b)

**Independent test**: `backlog.r8_311.ac04`, `backlog.r8_311.ac05`

- [ ] T008 [P] [US3] Write slot `editRowNoOverlap` (ac04) in tests/gui/test_studio_pages.cpp: at the window minimum width, 1280 and 1920 px, default and largest text scale, every pair of visible buttons in the Edit top row (tab bar tabs, the tab bar scroll arrows and RollResizeBar buttons) is disjoint; `editRowMore` (spoken name "More actions") holds the actions that do not fit, Tab reaches it and Enter opens it (PF-3)
- [ ] T009 [P] [US3] Write slot `tracksHeaderElided` (ac05): Tracks dock at 200 px, each TrackPanel header fits or its drawn text ends with "…", and its tooltip and accessible text equal the full label (PF-4)
- [ ] T010 [US3] Add the overflow to src/gui/roll_resize_bar.h and src/gui/roll_resize_bar.cpp: a QToolButton `editRowMore` (accessible name "More actions", InstantPopup) whose menu holds the QActions of buttons hidden because they do not fit; on resize, hide buttons from the right until the bar fits its width and put their actions in the menu
- [ ] T011 [US3] In src/gui/editors.cpp TrackPanel: `horizontalHeader()->setTextElideMode(Qt::ElideRight)`; set each header item's tooltip and `Qt::AccessibleTextRole` to the full label

## Phase 6: User Story 4 - Saved layouts and named Compare views (P2, 2584a)

**Independent test**: `gui.studio_pages.saved_layouts`, `gui.studio_pages.compare_views_named`

- [ ] T012 [US4] Write slot `savedLayoutsRestored` in tests/gui/test_studio_pages.cpp: hide one default panel on Edit/Simple and on Arrange/Professional, close the window (saves), open a new window on the same settings file, both come back; Reset layout on Edit/Simple restores its defaults and clears `shell/layout/edit/simple` (PF-5)
- [ ] T013 [US4] Write slot `compareViewsNamed`: the literal list browser, diff, side_by_side, ab, metrics, notes, preferences, ranking, revision; each `tab:dockCompare/<id>` from resources/ux/ia-catalogue.json opens through the Panels anchor and shows a tab whose text is its catalogue name (PF-6)
- [ ] T014 [US4] Fix any product gap the two slots expose in src/gui/studio_shell.cpp (expected none: tests only)

## Phase 7: Polish

- [ ] T015 Run the MG-534 clip scan and `gui.menu_letters_free`; keyboard.md (tools/repo_check/data/ux/keyboard.md) stays unchanged because no menu item or shortcut is added
- [ ] T016 Add rows for new tests dropped by the gate core filter to tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted)
- [ ] T017 Run the feature CTest regex through the test token; record results in quickstart.md

## Dependencies

- T002 before the slots. US1, US2 and US4 independent; US3 (2584b) independent of 2584a code but shares the test file (sequential edits).

## Parallel examples

- T003 (core check) with T008/T009 (different files from T004).

## Implementation strategy

MVP = Phases 1-3. Then US2, US4 (finishing 2584a), then US3 (2584b).

## Phase 8: Convergence

- [ ] T018 Add `instrumentBrowserDock` to the Simple Arrange default in src/shell/layout.cpp:71-72 per FR-001 and SC-001 (missing)
- [ ] T019 Make only the page in front set the stack's minimum (src/gui/studio_shell.cpp page switch) per FR-002 and SC-002 (missing)
- [ ] T020 Add the Edit top-row overflow "More actions" and the Tracks header elision per FR-003, FR-004, SC-003, SC-004 (missing)
- [ ] T021 Register and pass backlog.r8_311.ac01..ac05, gui.studio_pages.saved_layouts and gui.studio_pages.compare_views_named in the gate's product scope per FR-005..FR-009, SC-005, SC-006 (missing)
