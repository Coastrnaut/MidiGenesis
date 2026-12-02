# Tasks: MG-602 Simple and professional levels

**Input**: plan.md, spec.md, data-model.md, contracts/levels.md. **Tests**: required (test-first).

## Phase 1: Setup

- [X] T001 Register core.shell_levels and test_levels in tests/round4_workspace.cmake

## Phase 2: Foundational (Qt-free rule)

- [X] T002 Write failing tests/core_standalone/shell_levels_check.cpp: rule cases; "reason non-empty; id must be a catalogue item"; Simple table equals {items with minimumLevel == Simple} and catalogue table equals all non-retired ids (both directions); every primary item Simple; every Professional item has a Panels group, a route, a palette/panels/settings home or is a dialog/menu/action; every MG-395 default Simple dock is Simple
- [X] T003 Write failing tests/gui/test_levels.cpp (per level against the catalogue: composer and Compare tabs, open docks, Review hub actions; view-only across all workspaces; docks closed at Simple reopen); record red logs in .autonomy/evidence/MG-602/
- [X] T004 Implement include/midigenesis/shell/levels.h and src/shell/levels.cpp (tables generated from the catalogue; generator script saved in the evidence folder)

## Phase 3: User Story 1 - Simple shows the AI flow and core editing (P1)

- [X] T005 [US1] Implement LevelPresenter tab filtering for composerTabs and compareTabs in src/gui/level_presenter.h/.cpp

## Phase 4: User Story 2 - Professional reveals everything, switch any time (P1)

- [X] T006 [US2] Follow ShellPresentation::viewStateChanged; install once from src/gui/mainwindow.cpp for Studio 2.0 windows

## Phase 5: User Story 3 - view only (P1)

- [X] T007 [US3] Close only Professional docks open when Simple is chosen, remember and reopen them at Professional in src/gui/level_presenter.cpp

## Phase 6: User Story 4 - no hidden data (P2)

- [X] T008 [US4] addReviewHub: the MG-600 hub follows the level and the rule (explicit section requests reveal) in src/gui/level_presenter.cpp

## Phase 7: Polish

- [X] T009 Release build, core Release build, targeted tests (core.shell_levels, test_levels, test_review_hub, the MG-395 level tests) and governance/docs; logs in .autonomy/evidence/MG-602/

## Dependencies

T001 → T002/T003 → T004 → US1..US4 → polish.

## MVP

US1 + US3.

## Phase 8: Convergence

- [ ] T010 Call LevelPresenter::addReviewHub for the Review hub when it is added to the MG-596 Review page (same join as MG-600 T021) per FR-002 (partial; blocked: MG-596 not in main at the end of this branch)
