# Tasks: MG-441 Energy curve

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/energy-curve.md, quickstart.md
**Tests**: required (test-first). Real validation: none (no listening or user claim).

## Phase 1: Setup

- [X] T001 Add docs/round3/research/mg-441-energy-curve.md; add MG-441 to the informs lists of S310 and S062 in docs/research/sources.json, docs/research/source-register.md and docs/round3/research/research-review.md
- [X] T002 Declare the API in include/midigenesis/arrange/energy_curve.h ("0 <= v <= 1 and finite ... stored as round(v*100)/100"; errors energy.bad_section, energy.locked, energy.bad_value, energy.no_change)

## Phase 2: Foundational (tests first)

- [X] T003 Write tests/core_standalone/energy_curve_check.cpp and register `core.energy_curve` in tests/arrangement.cmake
- [X] T004 Build to record the red phase in .autonomy/evidence/MG-441/red-phase-build.log

## Phase 3: User Story 1 - Compare plan and result (P1)

- [X] T005 [US1] Implement buildEnergyCurve and EnergyCurve::text in src/arrange/energy_curve.cpp (measured = analysis::buildEvaluationView energy)
- [X] T006 [US1] Tests: per-bar measured equals the evaluation view, per-bar target equals the covering section, section means/differences, overlap, no sections, no notes, read-only (SC-001)

## Phase 4: User Story 2 - Target-only edits (P1)

- [X] T007 [US2] Implement setEnergyTarget in src/arrange/energy_curve.cpp
- [X] T008 [US2] Tests: only sections[i].energy differs (JSON equal after restoring it), undo exact, rounding, refusals (locked, out of range, NaN, unchanged, bad index) (SC-002)

## Phase 5: User Story 3 - Explicit generation request (P2)

- [X] T009 [US3] Implement requestEnergyGeneration in src/arrange/energy_curve.cpp
- [X] T010 [US3] Tests: request bars/target/fingerprint, song unchanged, locked refused (SC-003)

## Phase 6: Studio panel (FR-007, FR-009)

- [X] T011 Write tests/gui/test_energy_curve_panel.cpp: naming scan, keyboard target edit is one undo step with notes identical and 0 requests, explicit request emits exactly 1 request with the song unchanged, locked refusal text, rebuild after a document change
- [X] T012 Implement src/gui/energy_curve_panel.{h,cpp} (`EnergyCurvePanel` with chart (dashed intended, solid measured), list, target editor, request button; not docked)
- [X] T013 Add capability-map rows in docs/round3/ux/capability-map.md

## Phase 7: Polish

- [X] T014 Release build, targeted + regression ctest, Qt-free core build and core ctest; logs and README in .autonomy/evidence/MG-441/
- [X] T015 Research, architecture and UX capability/inventory checks

## Dependencies

Setup -> red tests -> US1 -> US2 -> US3 -> panel -> polish. MVP: US1 + US2.

## Phase 8: Convergence

- [X] T016 State in the curve note that the relative scale is undefined when no bar has material (src/arrange/energy_curve.cpp, test in tests/core_standalone/energy_curve_check.cpp) per spec Edge Cases (partial)
