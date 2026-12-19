# Tasks: MG-1496 infill controls

**Input**: spec.md, plan.md, data-model.md, contracts/infill-controls.md
**Tests**: requested by the acceptance (`backlog.cap_0162.ac02_infill_honours_controls`).

## Phase 1: Setup

- [ ] T001 Declare `InfillControls` ("both or neither, 0 <= low <= high <= 127"; "polyphony >= 1"; "density empty = off; size 1 or endBar - startBar; each >= 0"; "busyness 0..1"), `RegenSpec::controls` and the five `RegenReport` counters in include/midigenesis/generators/edit.h

## Phase 2: Foundational

- [ ] T002 Refuse invalid controls with `regen.bad_controls` in the up-front validation of regenerateRegion in src/generators/edit.cpp

## Phase 3: User Story 1 - keep the infill inside my range (P1)

**Independent test**: a toy engine writing pitches 40..96 regenerates 4 bars with range 60..71; every new note is inside.

- [ ] T003 [US1] Implement the range step (fewest octaves, lower move on a tie, else leave out; pitched parts only) in src/generators/edit.cpp
- [ ] T004 [US1] Test the range on a pitched part and its absence on a drum part in tests/core_standalone/infill_controls_check.cpp

## Phase 4: User Story 2 - control how much the infill plays (P1)

- [ ] T005 [US2] Implement busyness, density (single or per-bar values) and polyphony, thinning by position strength, onset, pitch, in src/generators/edit.cpp
- [ ] T006 [US2] Test each limit per regenerated bar, kept notes counted for polyphony, density 0, and the report counters in tests/core_standalone/infill_controls_check.cpp

## Phase 5: User Story 3 - nothing changes without controls (P2)

- [ ] T007 [US3] Test that unset controls give the same event hash and report as before, and that each invalid control is refused with the song unchanged, in tests/core_standalone/infill_controls_check.cpp

## Phase 6: Polish

- [ ] T008 Register `backlog.cap_0162.ac02_infill_honours_controls` (PASS_REGULAR_EXPRESSION "infill_controls_check: OK") in tests/core/CMakeLists.txt
- [ ] T009 Build mg_core_tests through the build token; run the new test and the existing `core.regen` tests

## Dependencies

T001 -> T002 -> T003 -> T005; tests after their step; T008 before T009.

## Implementation strategy

MVP is US1 (the named failure); US2 and US3 complete the acceptance.
