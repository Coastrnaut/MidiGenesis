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

| Item | Met by | Gap |
|------|--------|-----|
| FR-001 (AC-1, AC-7) | src/arrange/energy_transitions.cpp:143-163 (planned/measured change, thresholds :28-32, contradiction :161); tests/core_standalone/mg2503_energy_transitions_check.cpp:135-143 oracle01, :193-199 oracle07 | none |
| FR-002 (AC-1) | src/arrange/energy_transitions.cpp:51-65 shapeOf, outlier :35-49 (order unknown, steady, build, fade, spike, dip, uneven); tests/core_standalone/mg2503_energy_transitions_check.cpp:144-151 (7 shapes) | none |
| FR-003 (AC-5) | src/arrange/energy_transitions.cpp:135-139; tests/core_standalone/mg2503_energy_transitions_check.cpp:164-172 oracle05 | none |
| FR-004 (AC-6) | src/arrange/energy_transitions.cpp:165-192 (first melody note in bar, first covering chord, empty pcs = root :67-71); text :97-101 now names bar and pitch; tests/core_standalone/mg2503_energy_transitions_check.cpp:175-190 oracle06 | fixed here (bar missing from text) |
| FR-005 (AC-4) | src/arrange/energy_transitions.cpp:109-110, text :83; tests/core_standalone/mg2503_energy_transitions_check.cpp:156-161 oracle04 | none |
| FR-006 | src/arrange/energy_transitions.cpp reads buildEnergyCurve only; tests/core_standalone/mg2503_energy_transitions_check.cpp:203-212 ac04 (curve text, song JSON, MG-441 note unchanged); no registry row (grep metric_registry: no change) | none |
| FR-007 | tests/core_standalone/mg2503_energy_transitions_check.cpp:79 reverted(), :233-245 planted() for ac01/04/05/06/07; tests/arrangement.cmake:182-195 *_planted twins | none |
| SC-001 | oracle01 + oracle07 (density edit clears 1 of 1) | none |
| SC-002 | oracle01 shape loop 7 of 7; oracle05 marked == 1 | none |
| SC-003 | oracle06 four outcomes plus the empty-pc case | none |
| SC-004 | five planted twins; ac04 MG-441 curve text byte-equal before/after | none |
| AC-2, AC-3 | not in this id (spec "Scope of this id": proposed split) | split, not built |

Constitution: Qt-free (arrange module, mg_core), offline, deterministic; no conflict. Checklists 0 unticked.
Coverage 7/7 FR, 4/4 SC have tasks (T003-T010). Ambiguity 0, duplication 0, critical 0.
