# Tasks: MG-535 Resizable text

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/text-size-menu.md](contracts/text-size-menu.md)
**Tests**: required (test-first). Optional real validation (a person at Windows 200 % text size) is MG-540, owner pending.

## Phase 1: Setup

- [X] T001 Write tests/gui/test_text_scale.cpp (clamp and range with static_assert; follow-system default; menu choice persists into a new window; legibility at 100/150/200/225 %; planted clipped label) and mark it RUN_SERIAL in tests/CMakeLists.txt
- [X] T002 Red phase: configure and build `test_text_scale` before `text_scale.h` exists; save .autonomy/evidence/MG-535/red-phase.log

## Phase 2: User Story 1 - Follow the Windows text size (P1)

- [X] T003 [US1] Add src/gui/text_scale.h/.cpp: constants ("0 = follow Windows, or 100..225 (clamped)"), clampTextScale, systemTextScalePercent (read only), TextScaleController (preference, effectivePercent, setPreference stores `ui/textScale` at once and applies the application font, load, setSystemPercentForTest, buildMenu)
- [X] T004 [US1] Hook MainWindow (src/gui/mainwindow.h/.cpp): own the controller with the settings path, load before the first show, add View > Text si&ze, `textScale()` accessor

## Phase 3: User Story 2 - Prompt, notices and save status legible (P1)

- [X] T005 [US2] Add keepMinimumLines, mirrorStatusMessage and clippedText to src/gui/text_scale.cpp
- [X] T006 [US2] CompositionWizard (src/gui/panels.cpp): prompt objectName `wizardPrompt`, at least 3 lines at every size, bar estimate wraps
- [X] T007 [US2] MainWindow: mirror the status bar message into tooltip and accessible description

## Phase 4: Polish

- [X] T008 [P] docs/round3/ux/keyboard.md rows for the 7 actions; capability map rows (menuTextSize and actions, wizardPrompt)
- [X] T009 [P] docs/round3/research/mg-535-resizable-text.md, source S712 in sources.json, source-register.md, research-review inventory
- [X] T010 Release build, ctest test_text_scale, test_keyboard_action_map, test_accessible_naming, test_focus_traversal, test_studio, ux.*; Qt-free core build unaffected (no core change); logs in .autonomy/evidence/MG-535/

## Dependencies

T001 → T002 → T003 → T004 → T005..T007 → T008..T010. US1 is the MVP.

## Requirement map

| Requirement | Tasks |
|---|---|
| FR-001, FR-002, FR-003 | T001, T003, T004 |
| FR-004 | T001, T005, T006 |
| FR-005, FR-006 | T001, T005, T007 |
| FR-007 | T001, T005 |
| NFR-001, NFR-002 | T008, T010 |

## Phase 5: Convergence

- [X] T011 Record in docs/round3/research/mg-535-resizable-text.md why scripts/ux_inventory.py, tests/tools/ux_baseline.cpp and the MG-303/MG-314 references changed (the named prompt `wizardPrompt` replaces the placeholder-text key; the inventory oracle also reads text_scale.cpp) per plan: touch points (unrequested)
