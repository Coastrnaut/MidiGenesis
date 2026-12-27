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

- [x] T008 Run the regression regex and confirm the energy curve text is unchanged (ticked 2026-12-26 from the log: core.energy_curve "Passed", #4797, gate 8, MG-1807 run 20261226T203601Z at c2fe184ad3, test-product.log; energy_preview_check.cpp:111 compares the curve text; confirmed by the outside closeout read of 2026-12-26, section B)
- [x] T009 Targeted tests per cycle-time rule 2 plus the product guards: the results are gate 8's test-product.log (MG-1807 run 20261226T203601Z at c2fe184ad3: core.energy_curve #4797 and backlog.mg_3023.ac01_preview_layers_controllers #4798 "Passed") and t4.log:845 ("backlog.mg_3023.sc003_timing ... Passed"); there is no evidence/results.md (reworded 2026-12-26 as the closeout read asked; open for the reader's second look) (ticked 2026-12-26: met, outside reader's second look at 00ae157e28, closeout-gate8-reader.md section "Second look": gate 8 #4797, #4798 "Passed"; t4.log:845)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006/T007 -> T008/T009.

## Parallel examples

T002 (test scaffolding) can be written beside T003 (library).

## Implementation strategy

Single story; the studio panel follows as a separate split for the studio window slot.

## Convergence (outside read, gate 6, 2026-12-25)

- [x] T010 T008 and T009 closed from the named logs: gate 8's test-product.log (run 20261226T203601Z) and t4.log:845 (reworded 2026-12-26 as the closeout read asked; open for the reader's second look) (ticked 2026-12-26: met, outside reader's second look at 00ae157e28, closeout-gate8-reader.md section "Second look": gate 8 #4797, #4798; t4.log:845)
- [x] T011 The route to a person is split MG-4729 (the energy curve panel, studio window slot), named in the spec Notes; until it is built no command, action or tool shows the preview (ticked 2026-12-26: named at spec.md:84; MG-4729 is in the ledger, pending; confirmed by the outside closeout read of 2026-12-26, section B)
- [x] T012 Rows in song order when the stored sections, or the controller events, are not (FR-001, FR-003): src/arrange/energy_preview.cpp, `backlog.mg_3023.ac01_preview_layers_controllers` (ticked 2026-12-26 from the logs: backlog.mg_3023.ac01_preview_layers_controllers "Passed", #4798, gate 8, MG-1807 run 20261226T203601Z at c2fe184ad3, test-product.log; red in g6-converge-1 red-1.log:29 and :62 "backlog.mg_3023.layers: energy_preview_check: FAIL matchesPlanted(inOrder) && sectionEnergyPreviewText(inOrder) == text (line 135)"; confirmed by the outside closeout read of 2026-12-26, section B)
- [x] T013 SC-003 timed with the energy curve in `backlog.mg_3023.sc003_timing` (serial, full scope); no wall-clock limit in the gate-tier test; the curve no longer computes per-track metrics it does not read (ticked 2026-12-26 from the log: integration check t4.log:845 "Test #4800: backlog.mg_3023.sc003_timing ... Passed" (full scope, gate_scope.cmake:89, so not in the gate); no clock in the gate-tier modes; confirmed by the outside closeout read of 2026-12-26, section B)
