# Tasks: MG-608 Round 4 accessibility gate

**Input**: Design documents from `specs/608-mg-608-round-4-accessibility-gate/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/gate-report.md, quickstart.md

The gate test is the feature; test-first: the red run (findings before any fix) is logged before fixes.

## Phase 1: Setup

- [X] T001 Create tests/gui/test_round4_accessibility_gate.cpp skeleton (offscreen studio window factory with mocks, surface table `kSurfaces` with the 18 ids, finding collector, per-surface summary line) and set RUN_SERIAL/TIMEOUT 600 for it in tests/CMakeLists.txt

## Phase 2: Foundational (rule engine)

- [X] T002 Implement the rule helpers in tests/gui/test_round4_accessibility_gate.cpp: focusable-controls set of a root, Tab-cycle walk (reachability, traps), reading-order rule for dialogs (24 px tolerance, wrap allowed), naming via `namingDefects`, description rule for line edits, text edits, spin boxes, combo boxes, list/tree views and check boxes (`QAccessible::Description` non-empty), and per-widget text contrast (4.5:1) under `tokenPalette("light"|"dark"|"high-contrast")`, disabled widgets exempt

## Phase 3: User Story 1 - Keyboard (P1)

- [X] T003 [US1] Open the dialog/window surfaces (start_screen, connect_claude, local_offer, connection_status fallback, command_palette, settings_window, guided_tour) with their documented default focus in tests/gui/test_round4_accessibility_gate.cpp
- [X] T004 [US1] Open the panel/page surfaces (ai_song_flow, context_ai_actions, ai_activity, page_create, page_edit, page_arrange, page_review, panels_tab, level_switch, composer_tools, roles_cost_note) as main-window subtrees in their named states in tests/gui/test_round4_accessibility_gate.cpp
- [X] T005 [US1] Run the red pass and save the findings to .autonomy/evidence/MG-608/red-phase.log

## Phase 4: User Story 2 - Names and descriptions (P1)

- [X] T006 [US2] Fix naming and description findings in the owning src/gui/*.cpp files (accessible names/descriptions or tool tips)

## Phase 5: User Story 3 - Contrast (P1)

- [X] T007 [US3] Fix contrast findings (palette roles or token use) in the owning src/gui/*.cpp files

## Phase 1 follow-up: keyboard fixes

- [X] T008 [US1] Fix keyboard findings (default focus, Tab order, unreachable controls) in the owning src/gui/*.cpp files

## Phase 6: User Story 4 - Report (P2)

- [X] T009 [US4] Write scripts/round4_accessibility_gate_check.py per contracts/gate-report.md (surface list parsed from `kSurfaces`, owner rows pending, MG-540 claim patterns; `--self-test`) and register `governance.round4_accessibility_gate` and `_negative` in tests/CMakeLists.txt
- [X] T010 [US4] Write docs/round4/accessibility-gate.md (automated table with measured counts from the green run, findings fixed, owner rows NR-R4/HC-R4/AX-R4 pending, limitations)

## Phase 7: Polish

- [X] T011 Green run of test_round4_accessibility_gate plus regression (test_accessibility_gate, test_accessible_naming, test_first_run_accessibility, Round 4 surface tests, `^(governance|docs)\.`) with logs in .autonomy/evidence/MG-608/; core-release build unaffected

## Dependencies

T001 -> T002 -> T003/T004 -> T005 -> T006/T007/T008 -> T009/T010 -> T011.

## Phase 8: Convergence

- [X] T012 Save the green gate run, the MG-541 regression suites, `^(governance|docs)\.` and the core-release build/test logs in .autonomy/evidence/MG-608/ after merging main per T011, FR-004, SC-003 (partial)
