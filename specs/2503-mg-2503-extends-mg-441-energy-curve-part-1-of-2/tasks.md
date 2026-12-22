# Tasks: MG-2503 Extends MG-441 Energy curve (part 1 of 2)

**Input**: Design documents from `specs/2503-mg-2503-extends-mg-441-energy-curve-part-1-of-2/`
**Tests**: requested by the acceptance (backlog.r8_230.ac01/ac04/ac05/ac06/ac07 with planted twins).

## Phase 1: Setup

- [X] T001 Declare SectionShape, EnergyBoundary, SectionArrival, EnergyTransitionReport, kEnergyProxyNote and buildEnergyTransitions in include/midigenesis/arrange/energy_transitions.h (shape "steady | build | fade | spike | dip | uneven | unknown"; outcome "chord_tone | non_chord_tone | no_chord | no_melody_note"; direction "rise | drop | hold | unknown")

## Phase 2: Foundational

- [X] T002 In src/arrange/energy_transitions.cpp build the ordered section list (start bar, song order on ties, zero-bar sections skipped) from buildEnergyCurve and carry its errors through

## Phase 3: User Story 1 - Boundaries and contradictions (P1)

- [X] T003 [US1] Boundary matching and contradiction (thresholds +-0.05; boundary bars = last bar of the earlier, first bar of the later section; unknown when either has no material) in src/arrange/energy_transitions.cpp
- [X] T004 [US1] ac01 (boundaries) and ac07 (contradiction, cleared after a density edit) cases with planted twins in tests/core_standalone/mg2503_energy_transitions_check.cpp

## Phase 4: User Story 2 - Shapes and "average hides" (P1)

- [X] T005 [US2] Shape classification (FR-002 order) and averageHides (|mean - target| <= 0.10, not steady or unknown) in src/arrange/energy_transitions.cpp
- [X] T006 [US2] ac01 shape cases (all six shapes and unknown) and ac05 (average hides) with planted twin in tests/core_standalone/mg2503_energy_transitions_check.cpp

## Phase 5: User Story 3 - Arrival harmony (P2)

- [X] T007 [US3] Arrival harmony (first melody note in the section's first bar; first chord covering the onset; empty pitch classes use the root) in src/arrange/energy_transitions.cpp
- [X] T008 [US3] ac06 cases (four outcomes) with planted twin in tests/core_standalone/mg2503_energy_transitions_check.cpp

## Phase 6: User Story 4 - Proxy statement (P2)

- [X] T009 [US4] Proxy note and measurement kind in the report and its text(); ac04 case with planted twin, and the MG-441 curve text unchanged, in tests/core_standalone/mg2503_energy_transitions_check.cpp

## Phase 7: Polish

- [X] T010 Register the check program and the ten tests in tests/arrangement.cmake
- [X] T011 Build through the build token and run `^backlog\.r8_230\.|^core\.energy_curve$|^gui\.energy|energy_curve_panel` plus `^governance\.(interface_index|r6_test_honesty)$` through the test token

## Dependencies

T001 -> T002 -> (T003, T005, T007, T009) -> tests -> T010 -> T011. Stories are independent after T002.

## Implementation Strategy

MVP: US1 (boundaries and contradictions); then shapes, arrivals and the proxy note in the same file.

## Analyze (2026-12-22, redone in full)

Read spec, plan, tasks, contract and the code (src/arrange/energy_transitions.cpp) and check
(tests/core_standalone/mg2503_energy_transitions_check.cpp). One gap found and fixed: FR-004 and US3 scenario 2 name the
arrival note's bar, but `text()` printed only outcome, pitch and chord. The arrival line now reads
"`<label>` arrives on `<outcome>` (bar `<n>`, pitch `<p>` over `<chord>`)" (contract updated) and ac06 checks it.
