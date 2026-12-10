# Tasks: 7/8 2+2+3 through additiveMeter (MG-1065)

**Input**: spec.md, plan.md, data-model.md, contracts/additive.md, research.md, quickstart.md
**Tests**: required (hand rhythm fixture, SC-001..004).

## Phase 1: Setup

- [X] T001 Register `core.additive_meter` (mg_core_tests runner, PASS regex `additive_meter_check: OK`, TIMEOUT 300) in tests/additive_meter.cmake, included from tests/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Declare AdditiveDrumSpec (groups "positive integers", unit "ticks > 0", startBar ">= 0", bars ">= 1"), additiveDrumPattern and applyAdditiveAccents (accent "0..64, default 24") in include/midigenesis/generators/rhythm_guide.h

## Phase 3: User Story 1 - 7/8 drum loop on 2+2+3 (P1)

**Independent test**: two 7/8 bars at 480 PPQ; every onset against the hand fixture.

- [X] T003 [US1] Write the pattern section of tests/core_standalone/additive_meter_check.cpp: 2+2+3 kicks 0,480,960,1680,2160,2640 (110 on bar starts, 96 others), snares 960 and 2640, hats every 240 ticks (84 on group starts, 66 others), durations 60, last end <= 3360, sorted output; 3+2+2 kicks 0,720,1200 and snare 1200; refusals rhythm.meter_mismatch (4/4 map; 7/8 then 4/4 naming bar 1), gen.bad_meter (empty, 0 group, unit 0), rhythm.bad_span (bars 0, startBar -1)
- [X] T004 [US1] Implement additiveDrumPattern in src/generators/textures/rhythm_guide.cpp on additiveMeter (per-bar check before any output)

## Phase 4: User Story 2 - additive accents (P2)

- [X] T005 [US2] Write the accent section: fourteen eighths at velocity 80 over two 7/8 bars -> 104 at the six group starts, 80 elsewhere, onsets/durations unchanged; clamp at 127; off-grid note unchanged; 4/4 map refused (rhythm.meter_mismatch); accent 65 and -1 refused (rhythm.bad_accent); input unchanged after each refusal
- [X] T006 [US2] Implement applyAdditiveAccents in src/generators/textures/rhythm_guide.cpp

## Phase 5: Polish

- [ ] T007 Build and run `^core\.(additive_meter|rhythm_guide)$` (parity pins, SC-004) and `^(governance|docs)\.` through the tokens; log under specs/1065-mg-1065-seven-eight-additive-meter/evidence/
- [X] T008 Run quickstart.md; tick tasks

## Dependencies

T001, T002 -> US1 (T003 -> T004) -> US2 (T005 -> T006) -> T007 -> T008. US2 depends only on T002.
Parallel: T003 and T005 are in the same file (sequential); T004 and T006 same file (sequential).

## Implementation strategy

MVP = US1 (the drum unit MG-1067 uses); US2 adds the groove.

## Phase 6: Convergence

- [X] T009 Record the negative-start refusal `rhythm.bad_tick` of the accent groove in contracts/additive.md and include/midigenesis/generators/rhythm_guide.h and test it in tests/core_standalone/additive_meter_check.cpp, per FR-003 (unrequested)
