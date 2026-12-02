# Tasks: Main window layout redesign (MG-596)

**Input**: spec.md, plan.md, data-model.md, contracts/studio-pages-api.md, research.md, quickstart.md
**Tests**: required (constitution V, test-first with red logs in .autonomy/evidence/MG-596/).

## Phase 1: Setup

- [X] T001 Commit the page/Panels API seam headers (include/midigenesis/shell/pages.h, ia_catalogue.h, src/gui/studio_pages.h, src/gui/panels_tab.h, src/gui/studio_shell.h)
- [X] T002 Register tests in tests/round4_workspace.cmake (core.shell_pages; test_studio_pages RUN_SERIAL) and include it from tests/CMakeLists.txt

## Phase 2: Foundational (tests first)

- [X] T003 [P] Write Qt-free check tests/core_standalone/shell_pages_check.cpp: page ids/labels/digits, workspace<->page mapping, review sections, panelRefForItem (dock/tab/panel/unknown), builtPanelDocks, panelsTabOnlyDock, stepsToPanel, parseIaCatalogue negatives (missing section, duplicate id, unknown group), every embedded catalogue panel resolves to a managed dock (FR-004, FR-012)
- [X] T004 [P] Update tests/core_standalone/shell_layout_check.cpp, shell_consolidation_check.cpp: 26 docks, data-model page table, every dock on a page or Panels-tab-only, kLayoutVersion 596
- [X] T005 Record red logs (build failure / failing checks) in .autonomy/evidence/MG-596/red-phase.log
- [X] T006 Embed docs/round4/ux/ia-catalogue.json into mg_core in src/CMakeLists.txt (configure-time bytes)
- [X] T007 Implement src/shell/ia_catalogue.cpp (parse with mg::Json) and src/shell/pages.cpp
- [X] T008 Update src/shell/layout.cpp panel catalog (+dockRegionLocks, dockArrangementTemplates, dockTimelineCompare, dockAgentOverlay) and page table per data-model.md; kLayoutVersion 596 in include/midigenesis/shell/layout.h

## Phase 3: User Story 1 - Create with AI first (P1)

**Independent test**: Ctrl+1 shows createAiCard before composePage; createComposeWithAi shows the AI composer on Compose with AI; no provider contact.

- [X] T009 [US1] Write tests in tests/gui/test_studio_pages.cpp: createLayoutAiFirst, composeWithAiFromCreate (no send, consent unchanged)
- [X] T010 [US1] Build the Create page (createPage: AI card with connection words + composePage beside) in src/gui/studio_shell.cpp

## Phase 4: User Story 2 - Four pages with panels (P1)

**Independent test**: layout per page x level equals the table; primary items reached without the View menu; invariants while playing.

- [X] T011 [US2] Tests in tests/gui/test_studio_pages.cpp: fourPageTabs (names, keys, accessible names), layoutPerPageAndLevel (8 combos + History), builtPanelsHosted, primaryWithoutViewMenu (catalogue primary items), switchingKeepsSongSelectionTransport (playing, locks)
- [X] T012 [US2] Page tab bar with 4 tabs and page mapping in onViewState; page(Workspace) returns the page widget, in src/gui/studio_shell.cpp
- [X] T013 [US2] Host RegionLockPanel, ArrangementTemplatePanel, TimelineComparisonPanel, AgentOverlayPanel docks with shellDock in src/gui/studio_shell.cpp
- [X] T014 [US2] Retire the duplicate Transport > Return to start menu entry; View > Workspaces texts (Create, Edit, Arrange, Review, Review > History) in src/gui/studio_shell.cpp

## Phase 5: User Story 3 - One Review page (P2)

- [X] T015 [US3] Tests: reviewSectionsAndKeys (Ctrl+4 overview even from History, Ctrl+5 History, section click sets workspace, restart restores) in tests/gui/test_studio_pages.cpp
- [X] T016 [US3] Review page (reviewPage, reviewSections with analyzePage and historyPage) in src/gui/studio_shell.cpp

## Phase 6: User Story 4 - Classic unchanged (P2)

- [X] T017 [US4] Test classicHasNoPages in tests/gui/test_studio_pages.cpp; update tests/gui/test_shell_parity.cpp only for documented differences (docs/round3/ux/shell-parity.md)
- [X] T018 [US4] Update tests/gui/test_workspace_switcher.cpp, test_professional_mode.cpp, test_simple_mode.cpp for four page tabs and the new page table (each change commented)

## Phase 7: User Story 5 - Page seam (P3)

- [X] T019 [US5] Test addToPageSeam (named dock on Arrange both/pro, refused unnamed, review section add/refuse) in tests/gui/test_studio_pages.cpp
- [X] T020 [US5] Implement src/gui/studio_pages.cpp and merge addedPanels into StudioShell::applyLayout

## Phase 8: Polish and documentation

- [X] T021 [P] Catalogue: current/reachable_today of moved items; catalogue tab:dockComposer/ai_song, action:actionStartScreen, new dock covers; checker prints reachable count, accepts window-owned shortcuts (scripts/ia_catalogue_check.py, docs/round4/ux/ia-catalogue.json/.md)
- [X] T022 [P] docs/round3/ux/keyboard.md (Ctrl+1..5 pages), docs/round3/ux/capability-map.md, docs/round3/ux/inventory.* (scanner run), docs/round4/ux/information-architecture.md (owner decisions, built status)
- [X] T023 Run keyboard journey/action map, accessibility gate, ux.*, governance, docs, classic suites; fix regressions
- [X] T024 Core-only Release build and core.shell_* tests; save logs in .autonomy/evidence/MG-596/
- [X] T025 Scoped commit for MG-596

## Dependencies

Phase 1 -> Phase 2 -> US1/US2 (same file, sequential) -> US3 -> US4 -> US5 -> Polish. T003/T004 parallel; T021/T022 parallel.

## Implementation strategy

MVP = US1 + US2 (pages with panels, AI-first Create). Then Review, classic proof, seam, docs.

## Requirement map

FR-001 T011/T012; FR-002 T015/T016; FR-003 T009/T010; FR-004 T003/T008/T011/T013; FR-005 T011/T021; FR-006 T014;
FR-007 T011; FR-008 T017/T018; FR-009 T019/T020; FR-010 T021/T022; FR-011 T011/T023; FR-012 T003/T024.

## Phase 9: Convergence

- [X] T026 Record in .autonomy/evidence/MG-596/notes.md why the ArrangementTemplatePanel preview now reads the non-flushing display token (hosting it made every song change store pending edits; a failing store re-entered the preview until the stack overflowed) and why the inventory scanner and IA checker accept the main-side MG-588 parameter names and window-scoped MG-594 shortcuts per plan: Design (unrequested)
