# Tasks: MG-465 Composer accessibility

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/composer-access.md, quickstart.md
**Tests**: required (constitution V; red log before implementation).

## Phase 1: Setup

- [X] T001 Register `core.composer_access` (composer_access_check, mg_core) in tests/composer_controls.cmake and mark `test_composer_accessibility` RUN_SERIAL with a 300 s timeout
- [X] T002 Add include/midigenesis/shell/composer_access.h per the contract with a stub src/shell/composer_access.cpp (empty catalogue)

## Phase 2: Foundational (tests first)

- [X] T003 Write tests/core_standalone/composer_access_check.cpp: catalogue non-empty, unique tab ids and (tab, object) pairs, each control's tab exists, all four kinds present, hosted tabs flagged needsWorkspace
- [X] T004 Write tests/gui/test_composer_accessibility.cpp (Studio 2.0 window, real workspace dir, one seeded failed remote task): tab order equals the catalogue; each control found after raising its tab and ensuring its host, named, Tab-focusable or a named status label; MG-529 scan per tab = 0 defects; Tab leaves each focusable control; no composer access key equals a live menu-bar access key and none repeats within a tab; offline-fallback refusal then choice produce assertive then polite alerts and keep focus; decision rows contain words for their states
- [X] T005 Record failing runs in .autonomy/evidence/MG-465/red-phase.log

## Phase 3: User Story 1 - keyboard reachable (P1)

- [X] T006 [US1] Implement the catalogue in src/shell/composer_access.cpp (FR-001)
- [X] T007 [US1] Implement src/gui/composer_tabs.{h,cpp}: ComposerServices and WorkspacePanelHost (lazy per workspace, placeholder text, latest open session binding) (FR-007)
- [X] T008 [US1] Add the composer tabs in src/gui/studio_shell.cpp in catalogue order (FR-002, FR-007)

## Phase 4: User Story 2 - names (P1)

- [X] T009 [US2] Fix any naming-scan defects found on the new composer tabs (accessible names, headings) in the affected panels (FR-003)

## Phase 5: User Story 3 - actionable status announced (P1)

- [X] T010 [US3] Add statusPosted(text, assertive) to src/gui/offline_fallback_panel.{h,cpp} and src/gui/cost_token_panel.{h,cpp}; connect to MainWindow::alertCenter() in src/gui/studio_shell.cpp (FR-004, FR-005)

## Phase 6: User Story 4 - no colour-only decisions; access keys (P2)

- [X] T011 [US4] Move clashing access keys (F, E, G, T, N, V, H) in the composer panels' captions to other letters, unique per panel (FR-008)
- [X] T012 [US4] Assert row texts of approvals, offers and cost rows name their state (FR-006)

## Phase 7: Polish

- [X] T013 [P] Capability-map rows for the new host/placeholder objects; regenerate docs/round3/ux/inventory.*; docs/round3/research/composer-accessibility.md; S833 in the source register
- [X] T014 Release build, targeted ctest and regressions (MG-447..461 panel tests, dock consolidation, naming, focus, keyboard map, accessibility gate, ux.*), core Release build and core ctest; logs in .autonomy/evidence/MG-465/
- [X] T015 Commit (scoped, no attribution)

## Dependencies

Setup -> red -> US1 -> US2 -> US3 -> US4 -> Polish.

## Real validation (optional, separate)

The Narrator walkthrough of the composer is owner-pending (MG-540); not part of this gate.
