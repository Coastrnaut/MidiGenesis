# Tasks: Energy section inspection (MG-1438)

## Phase 1: Setup

- [ ] T001 Confirm the touched files are outside other slots (analysis/evaluation_view, arrange/energy_curve, gui/energy_curve_panel, tests)

## Phase 2: Foundational

- [ ] T002 Keep the busiest-bar denominator in EvaluationView (`energyScaleRaw` "0 when no material", `energyScaleBar` "unset when no material") in include/midigenesis/analysis/evaluation_view.h and src/analysis/evaluation_view.cpp
- [ ] T003 Copy it into EnergyCurve (`scaleRaw`, `scaleBar`) and count `barsWithMaterial` per section in include/midigenesis/arrange/energy_curve.h and src/arrange/energy_curve.cpp

## Phase 3: User Story 1 - inspect one section (P1)

**Independent test**: `backlog.cap_0125.ac01_inspect_energy_section`

- [ ] T004 [US1] Add `SectionInspection` and `inspectEnergySection(curve, section)` (error `energy.bad_section`) with `text()` per contracts/section-inspection.md in include/midigenesis/arrange/energy_curve.h and src/arrange/energy_curve.cpp
- [ ] T005 [US1] Write tests/core_standalone/energy_section_inspect_check.cpp (planted song: bar 3 empty, bar 6 busiest raw 2.00, overlap, empty section, empty song, bad index) and register `backlog.cap_0125.ac01_inspect_energy_section` in tests/arrangement.cmake
- [ ] T006 [US1] Show the inspection in a QLabel `energySectionInspection` (accessible name and description) with `inspectionText()`, refreshed on selection and document changes, in src/gui/energy_curve_panel.h and src/gui/energy_curve_panel.cpp
- [ ] T007 [US1] Add an inspection slot to tests/gui/test_energy_curve_panel.cpp (selected section text names "of 2 bars" and "busiest bar"; changes with the selection)

## Phase 4: Polish

- [ ] T008 Run core.energy_curve, the new test and the panel GUI test

## Dependencies

T002 → T003 → T004 → T005; T004 → T006 → T007; T008 last.
