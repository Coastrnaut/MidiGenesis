# Tasks: MG-399 Dock consolidation

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/consolidation-contract.md, quickstart.md
**Tests**: required (constitution V). Red phase recorded in `.autonomy/evidence/MG-399/`.

## Phase 1: Setup

- [X] T001 Register `shell_consolidation_check` (core.shell_consolidation) and mark `test_dock_consolidation` RUN_SERIAL in tests/shell.cmake

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write tests/core_standalone/shell_consolidation_check.cpp (table integrity per contracts/consolidation-contract.md; no old dock in the catalog; Professional union = catalog; redirectFor)
- [X] T003 [P] Update tests/core_standalone/shell_layout_check.cpp for the consolidated catalog
- [X] T004 [P] Write tests/gui/test_dock_consolidation.cpp (merged docks hold the same widget objects; old docks never visible over all workspaces and levels; 4 commands open the matching tab with focus inside; showPanel redirect; parityAccounts and parityKeyFile; kept pairs visible with distinct labels; capability-map objects of the old docks reachable; classic: 16 docks unchanged; no network object)
- [X] T005 Build and record the red phase in .autonomy/evidence/MG-399/red-phase-build.log

## Phase 3: User Story 1 - One place for providers (P1)

- [X] T006 [US1] Consolidation table in include/midigenesis/shell/consolidation.h and src/shell/consolidation.cpp; catalog and layouts in src/shell/layout.cpp; kLayoutVersion bump in include/midigenesis/shell/layout.h
- [X] T007 [US1] StudioShell::consolidateDocks() building dockProviders (Setup, Provider studio tabs), hiding the 4 parity-proven twins and relabelling kept look-alikes in src/gui/studio_shell.cpp
- [X] T008 [US1] Panel redirect hook in src/gui/mainwindow.{h,cpp} (showPanel consults it first; classic installs none)

## Phase 4: User Story 2 - One place for AI composer work (P1)

- [X] T009 [US2] dockComposer (Session, Workbench tabs) with the existing widgets in src/gui/studio_shell.cpp

## Phase 5: User Story 3 - Diagnostics and classic intact (P2)

- [X] T010 [US3] Verify diagnostics reachable and classic unchanged via T004 and classic regression suites

## Phase 6: Polish

- [X] T011 [P] Research note docs/round3/research/dock-consolidation.md; source S723 in the source register and research review
- [X] T012 [P] capability-map.md (duplicates section decisions, new rows for dockProviders, dockComposer, providersTabs, composerTabs, placeholders), keyboard.md note, UX inventory regeneration
- [X] T013 Release build, targeted ctest, Qt-free core build and checks; logs in .autonomy/evidence/MG-399/
- [X] T014 Evidence README and scoped commit

## Dependencies

T001 -> (T002, T003, T004) -> T005 -> US1 -> US2 -> US3 -> Polish.

## Implementation strategy

MVP = US1 + US2; US3 is verification.

## Phase 7: Convergence

- [X] T015 Require keyboard focus inside the merged dock for each of the 4 old View > Panels commands on an active window in tests/gui/test_dock_consolidation.cpp per SC-002 (partial)
