# Tasks: MG-536 Reduced motion

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/view-menu.md](contracts/view-menu.md)
**Tests**: required (test-first). Optional real validation (Windows animations off, a person opening menus) is MG-540.

## Phase 1: Setup

- [X] T001 Write tests/gui/test_reduced_motion.cpp (system default, persistence without Save layout, 6 effects plus dock animation, follow in the Studio 2.0 shell and layered roll, object scan with planted negatives) and mark it RUN_SERIAL in tests/CMakeLists.txt
- [X] T002 Red phase: build `test_reduced_motion` before `motion_prefs.h` exists; save .autonomy/evidence/MG-536/red-phase.log

## Phase 2: User Story 1 - Motion off, remembered (P1)

- [X] T003 [US1] Add src/gui/motion_prefs.h/.cpp: systemAnimationsEnabled (read only) with a test override, kMotionEffects (6, static_assert), applyMotion, enabledMotionEffects, MotionPreferences (`ui/reducedMotion`: "absent: follow Windows", `ui/followPlayhead`: default true; written on every change)
- [X] T004 [US1] MainWindow: load and apply both preferences in the constructor; setReducedMotion applies through applyMotion and stores at once

## Phase 3: User Story 2 - Follow playhead (P1)

- [X] T005 [US2] applyFollow in src/gui/motion_prefs.cpp (shell shared playhead, every LayeredRollWidget); MainWindow View > &Follow playhead (`actionFollowPlayhead`, checkable), setFollowPlayhead/followPlayhead

## Phase 4: User Story 3 - No required animation (P2)

- [X] T006 [US3] animationFindings in src/gui/motion_prefs.cpp; test it on classic and studio2 windows and on planted negatives

## Phase 5: Polish

- [X] T007 [P] docs/round3/ux/keyboard.md row (Alt+V, F); capability map row; MG-302 inventory regenerated
- [X] T008 [P] docs/round3/research/mg-536-reduced-motion.md; source S713 in sources.json, source-register.md, research-review inventory
- [X] T009 Release build; ctest test_reduced_motion, test_studio, test_keyboard_action_map, test_accessible_naming, test_text_scale, shell tests, ux.*; logs in .autonomy/evidence/MG-536/

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007..T009.

## Requirement map

| Requirement | Tasks |
|---|---|
| FR-001, FR-002, FR-003 | T001, T003, T004 |
| FR-004 | T001, T005 |
| FR-005 | T001, T006 |
| NFR-001, NFR-002 | T007, T009 |

## Phase 6: Convergence

- [X] T010 Record in docs/round3/research/mg-536-reduced-motion.md that animationFindings reports running or paused animations only (Qt's dock-layout geometry animators always exist, stay stopped and run only while the window is animated) per plan: animationFindings (partial)
