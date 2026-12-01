# Tasks: MG-501 Loop region audition

**Input**: Design documents from `specs/501-mg-501-loop-region-audition/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/loop-region.md

Tests are required (constitution V). Real-validation (owner-pending, never claimed): listening to loops on speakers.

## Phase 1: Setup

- [X] T001 Register `core.loop_region` in tests/candidate_comparison.cmake and mark test_loop_region_audition RUN_SERIAL
- [X] T002 [P] Register source S884 and write docs/round3/research/mg-501-loop-region-audition.md

## Phase 2: Foundational

- [X] T003 Declare include/midigenesis/core/loop_region.h (kMaxLeadBars = 8, LoopRegion, planLoopRegion with errors `transport.loop_bars`, `transport.loop_context`) with a stub in src/core/loop_region.cpp

## Phase 3: User Story 1 - Loop the selected bars with context (P1)

- [X] T004 [US1] Write tests/core_standalone/loop_region_check.cpp: 14-bar fixture (90 BPM from bar 9, 3/4 from bar 11) with hand-written bar starts and seconds; bars 9-10 with 1+1 bars -> ticks 13440-20640, 14.000-23.333 s; every bar exact; clamping at both ends; refusals; song bytes unchanged (FR-001, FR-002, SC-001); red log in .autonomy/evidence/MG-501/red-phase.log
- [X] T005 [US1] Implement src/core/loop_region.cpp

## Phase 4: User Stories 2 and 3 - Nothing else changes; survives A/B (P1)

- [X] T006 [US2] Write tests/gui/test_loop_region_audition.cpp: loop bounds and start position equal the hand values; renders and loads unchanged; PCM fingerprint unchanged; refused request keeps the loop; clear removes it; inputs unchanged; A/B switch keeps the loop (FR-003..FR-005, FR-007, SC-002, SC-003)
- [X] T007 [US2] Add setLoopRegion/clearLoop/loopRegion to src/gui/ab_audition_controller.{h,cpp} (refuse unloaded, stale and external output; reset on load; loop text in describe)

## Phase 5: User Story 4 - Keyboard and words (P2)

- [X] T008 [US4] Extend test_loop_region_audition.cpp panel slot (names, spin box ranges = song bars, keyboard entry, Space on Loop/Clear, loop text) and add the loop controls to src/gui/ab_audition_panel.{h,cpp}; add them to docs/round3/ux/capability-map.md (FR-006)

## Phase 6: Polish

- [X] T009 Build Release targets and the Qt-free core (Release preset); targeted ctest plus MG-500 and transport regressions; logs and README in .autonomy/evidence/MG-501/
- [X] T010 Run python -I scripts/research_check.py, python -I scripts/ux_capability_check.py and ctest -R "^(governance|docs)\."; commit

## Dependencies

Setup -> Foundational -> US1 -> US2/US3 -> US4.

## Implementation strategy

MVP = US1 (exact map) + US2 (no unrelated changes).

## Phase 7: Convergence

- [X] T011 Extend tests/gui/test_loop_region_audition.cpp: with the external MIDI output (mock port) selected, setLoopRegion is refused with ab.loop_external and no loop is set per Spec Edge Cases (partial)
