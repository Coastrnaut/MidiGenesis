# Tasks: MG-406 Shell integration

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/shell-integration-contract.md, quickstart.md
**Tests**: test-first (red phase recorded before implementation).

## Phase 1: Setup

- [X] T001 Register `core.shell_integration` in tests/shell.cmake and add `test_shell_parity` to the RUN_SERIAL list there

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write tests/core_standalone/shell_integration_check.cpp: startup table of at least 8 command lines from contracts/shell-integration-contract.md (no flag, both forms, both names, case, last wins, unknown, missing value, unrelated arguments), unknown message names the value and "classic"/"studio2", preference rules (keymap/ shared, window/state per shell, unknown key none, longest prefix), dockStateKey, ParityReport counting; static_assert on kDefaultShell
- [X] T003 [P] Write tests/gui/test_shell_parity.cpp: menu-bar walk of a classic and a Studio 2.0 window with the same settings (same command in a Studio 2.0 menu, same default keys; one override saved in classic seen in Studio 2.0 and back), docks reachable or redirected (MG-399), theme choice and reduced motion carried both ways, dock arrangement per shell, offline Studio 2.0 builds no provider chain, mock compose / provider check / composer session from Studio 2.0 recorded by the one factory, end-to-end journey on a song workspace with reopen; print the parity summary
- [X] T004 Declare include/midigenesis/shell/integration.h with a stub src/shell/integration.cpp; record the failing run in .autonomy/evidence/MG-406/red-phase.log

## Phase 3: User Story 1 - nothing is lost (P1)

- [X] T005 [US1] Implement src/shell/integration.cpp (preferenceRules, preferenceRule, dockStateKey, reachId, ParityReport)
- [X] T006 [US1] Use dockStateKey(shellName()) in MainWindow::saveLayout/restoreLayout in src/gui/mainwindow.cpp

## Phase 4: User Story 2 - one provider pipeline (P1)

- [X] T007 [US2] Make the provider entry point checks of tests/gui/test_shell_parity.cpp pass on the Studio 2.0 window (fix any entry point that bypasses MainWindow::providerFactory, if found)

## Phase 5: User Story 3 - end to end (P1)

- [X] T008 [US3] Make the end-to-end journey of tests/gui/test_shell_parity.cpp pass (Compose, Edit, Arrange, Analyze, History, undo, workspace save and reopen)

## Phase 6: User Story 4 - default shell (P2)

- [X] T009 [US4] Implement chooseShell and unknownShellMessage in src/shell/integration.cpp; use them in src/gui/main.cpp (status message for an unknown value); keep MainWindow::Options::shell empty = classic; set kStudio2IsDefault only after T005-T008 pass

## Phase 7: Polish

- [X] T010 [P] Derive StudioDocument::displayToken from committedRevisionToken and document both in src/gui/document.{h,cpp}
- [X] T011 [P] docs/round3/ux/shell-parity.md (decision, evidence, preference table, how to start classic); capability-map and keyboard.md notes; inventory if changed
- [X] T012 [P] Research note docs/round3/research/mg-406-shell-integration.md; sources S768, S769; research checks
- [X] T013 Release build, targeted ctest (shell, keyboard, focus, provider, studio); Qt-free core build + core ctest; logs in .autonomy/evidence/MG-406/

## Dependencies

T001 -> T002/T003 -> T004 -> T005..T009 -> T010..T013. US1-US3 gate US4 (the default flips only after they pass).

## Parallel examples

T002 and T003 together; T010, T011 and T012 together.

## Implementation strategy

MVP: US1 (parity and preferences). Then US2, US3; US4 last, only when the gate passes.

## Phase 8: Convergence

- [X] T014 Add CTest `studio.startup_unknown_shell` (`--smoke-test --shell=unknown` starts the default shell and exits 0) in tests/CMakeLists.txt per FR-005 (partial)
