# Tasks: MG-423 Velocity lane

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/velocity-contract.md](contracts/velocity-contract.md), [research.md](research.md)
**Tests**: Required (test-first, Round 3 rules).

## Phase 1: Setup

- [X] T001 Register `core.pianoroll_velocity` in tests/pianoroll.cmake (tests/gui/test_velocity_lane.cpp is picked up by the tests/gui glob)

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/core_standalone/pianoroll_velocity_check.cpp: VelocityValues validation ("velocity 1..127", pairing, noop, locks, identity), lane mapping round trip, bars vs brute-force oracle
- [X] T003 Record the red-phase log in .autonomy/evidence/MG-423/red-phase.log
- [X] T004 Append `EditKind::VelocityValues` and `NoteVelocity` to include/midigenesis/pianoroll/edit.h; validation/apply/label in src/pianoroll/edit.cpp
- [X] T005 Create include/midigenesis/pianoroll/velocity.h and src/pianoroll/velocity.cpp (mapping, bars, hit, delta, ramp, edit builder)

## Phase 3: User Story 1 - Drag velocities (P1)

- [X] T006 [US1] Add randomized >= 2,000 drags (group and per-note) with bounds and identity checks to tests/core_standalone/pianoroll_velocity_check.cpp
- [X] T007 [US1] Implement `VelocityLaneGesture` drag in src/pianoroll/velocity.cpp

## Phase 4: User Story 2 - Ramps (P1)

- [X] T008 [US2] Add ramp oracle cases and randomized ramps to tests/core_standalone/pianoroll_velocity_check.cpp
- [X] T009 [US2] Implement ramp gesture and `rampVelocities` in src/pianoroll/velocity.cpp

## Phase 5: User Story 3 - Audition (P2)

- [X] T010 [US3] Add audition sequence checks (recording output) to tests/core_standalone/pianoroll_velocity_check.cpp
- [X] T011 [US3] Implement `VelocityAudition` in src/pianoroll/velocity.cpp

## Phase 6: User Story 4 - Keyboard and widget (P2)

- [X] T012 [US4] Write tests/gui/test_velocity_lane.cpp (drag to 127, group/per-note, Escape/focus loss, ramp line, keys, audition events, undo exact)
- [X] T013 [US4] Implement src/gui/velocity_lane.h and src/gui/velocity_lane.cpp; add `LayeredRollWidget::submitEdit` and `scene()` in src/gui/pianoroll_raster.h/.cpp

## Phase 7: Polish

- [X] T014 [P] Sources S614, S615 and docs/round3/research/velocity-lane.md; `python -I scripts/research_check.py`
- [X] T015 Release build + targeted ctest, core-only build + core ctest (-j 16); logs in .autonomy/evidence/MG-423/
- [X] T016 Commit MG-423

## Dependencies

T001 -> T002 -> T003 -> T004/T005 -> US1 -> US2 -> US3 -> US4 -> T015 -> T016; T014 parallel.

## Optional real validation (not claimed)

- Listening to the audition at changing velocities on a real device; human evaluation of the lane.
