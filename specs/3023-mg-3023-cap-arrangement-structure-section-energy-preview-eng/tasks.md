---
description: "Task list for MG-3023 section energy preview"
---

# Tasks: MG-3023 Section energy preview

**Input**: `specs/3023-mg-3023-cap-arrangement-structure-section-energy-preview-eng/` (plan.md, spec.md, data-model.md, contracts/section-energy-preview.md)

**Tests**: requested. **Feature CTest regex**: `^backlog\.mg_3023\.(ac01_(preview_layers_controllers|planted)|sc003_timing)$` | **Regression regex**: `^core\.energy_`

**Planted faults**: `planted` mode of the check program removes the chorus motion, then the outro exits, from the expected comparison input and requires both to be rejected.

## Phase 1: Setup

- [x] T001 (build-c.log rc 0; declared in the new energy_preview.h beside energy_curve.h) Declare `ControllerMotion` ("kind (cc | pitch_bend)", "direction (up | down | both)"), `SectionPreviewRow`, `sectionEnergyPreview(const Composition&)` and `sectionEnergyPreviewText` in `include/midigenesis/arrange/energy_curve.h`
- [x] T002 (test-final3.log: backlog.mg_3023.ac01_preview_layers_controllers and ac01_planted passed) Create `tests/core_standalone/energy_preview_check.cpp` (modes `layers` and `planted`) and register it in `tests/arrangement.cmake` after line 51 with tests `backlog.mg_3023.ac01_preview_layers_controllers` (PASS_REGULAR_EXPRESSION "energy_preview_check: OK layers") and `backlog.mg_3023.ac01_planted` ("energy_preview_check: OK planted \\(2 faults rejected\\)"), TIMEOUT 300

## Phase 2: User Story 1 - see what changes in each section (P1)

- [x] T003 (test-final3.log, ac01_preview_layers_controllers passed; in src/arrange/energy_preview.cpp) [US1] Implement `sectionEnergyPreview` in `src/arrange/energy_curve.cpp`: rows from `buildEnergyCurve(song).sections` (target, measured mean); entering and leaving parts from `analysis::partTrajectories(song)` sounding flags (first section: all sounding parts enter); part names "Name (role)" or the role name when unnamed; "no declared sections" when none
- [x] T004 (test-final3.log, ac01_preview_layers_controllers passed; red under planted-mg3023-controller-motions-dropped in red-g15-all-plants.log; in src/arrange/energy_preview.cpp) [US1] Implement controller motions in `src/arrange/energy_curve.cpp`: per (track, type, number) control changes and pitch bend with ticks in [section start, next section start); >= 2 distinct values; first, last, lowest, highest; direction up when values never fall and last > first, down for the reverse, else both; program changes listed as "program N -> M"; pressure ignored; names volume/pan/expression/sustain/modulation/brightness else "cc N"
- [x] T005 (test-final3.log, ac01_preview_layers_controllers passed) [US1] Implement `sectionEnergyPreviewText` per contracts/section-energy-preview.md ("no change" for empty lists)
- [x] T006 (test-final3.log, ac01_preview_layers_controllers passed) [US1] `layers` mode: intro (drums), verse (+bass), chorus (+pad, pad volume 70 -> 110), outro (-bass, -pad) gives exactly the four planted rows; a held controller (one value) is not listed; a boundary event belongs to the section that starts there; 200 bars x 16 tracks under 100 ms
- [x] T007 (test-final3.log, ac01_planted passed) [US1] `planted` mode: remove the chorus motion, then the outro exits; both comparisons must report a mismatch

## Phase 3: Polish

- [ ] T008 Run the regression regex and confirm the energy curve text is unchanged
- [ ] T009 Record results in `specs/3023-mg-3023-cap-arrangement-structure-section-energy-preview-eng/evidence/results.md`; targeted tests per cycle-time rule 2 plus `ctest --preset agent-ninja-product` (tests/ and CMake changed)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006/T007 -> T008/T009.

## Parallel examples

T002 (test scaffolding) can be written beside T003 (library).

## Implementation strategy

Single story; the studio panel follows as a separate split for the studio window slot.

## Convergence (outside read, gate 6, 2026-12-25)

- [ ] T010 T008 and T009 closed from a named log and evidence/results.md
- [ ] T011 The route to a person is split MG-4729 (the energy curve panel, studio window slot), named in the spec Notes; until it is built no command, action or tool shows the preview
- [ ] T012 Rows in song order when the stored sections, or the controller events, are not (FR-001, FR-003): src/arrange/energy_preview.cpp, `backlog.mg_3023.ac01_preview_layers_controllers`
- [ ] T013 SC-003 timed with the energy curve in `backlog.mg_3023.sc003_timing` (serial, full scope); no wall-clock limit in the gate-tier test; the curve no longer computes per-track metrics it does not read
