# Tasks: How a measurement moves through the sections

**Input**: design documents in `specs/1385-mg-1385-a-b-player-musician-measure/`
**Tests**: requested (constitution V), written with the code; their run is deferred to the final test run.

## Phase 1: Setup

- [x] T001 Add `include/midigenesis/analysis/section_trajectory.h` with the section cut and the entry of `data-model.md`

## Phase 2: Foundational

- [x] T002 Cut a section into a song of its own (notes, tempo, time signature, key, chords) in `src/analysis/section_trajectory.cpp` (FR-002)

## Phase 3: User Story 1 - Follow a measurement (P1)

**Goal**: one value per section, metric and version. **Independent test**: two versions that differ in one section.

- [x] T003 [US1] Measure each section in `src/analysis/section_trajectory.cpp` and match the sections of all versions in `src/orchestration/compare_metrics.cpp` (FR-001, FR-002, FR-007)
- [x] T004 [US1] Add the section table and the choice by selected rows to `src/gui/compare_metrics_panel.cpp` (FR-001, FR-004, FR-005, FR-006)

## Phase 4: User Story 2 - See what could not be measured (P1)

**Goal**: "unmeasured" with a reason, never 0. **Independent test**: a song with a silent section.

- [x] T005 [US2] Give the reasons for silent sections, missing sections and the registry's own unknown values in `src/analysis/section_trajectory.cpp` and `src/orchestration/compare_metrics.cpp` (FR-003)
- [x] T006 [US2] Draw the focused metric with gaps, line styles, point shapes and a spoken text in `src/gui/compare_metrics_panel.cpp` (FR-003, FR-005)
- [x] T007 [US2] Write `sectionTrajectoryUnmeasured` in `tests/gui/test_compare_metrics_panel.cpp`

## Phase 5: Checks

- [x] T008 Register `gui.compare_metrics.section_trajectory_unmeasured` in `tests/qt/CMakeLists.txt`, add its row to `tests/test-audit.tsv` and the new controls to `docs/lab/engineering/rounds/round3/ux/capability-map.md`
- [x] T009 Compile the touched targets in Release without a warning
- [x] T010 Run the new test and the panel's other tests (SC-001..SC-004); run deferred to the final test run (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

T001, T002, T003, then T004 and T005, then T006 and T007; T008..T010 last.

## Implementation strategy

T001..T005 give the honest table; T006 adds the drawing.

## Phase 6: Convergence (a test for each half)

- [x] T011 sectionTrajectoryUnmeasured: the intro differs while the chorus is equal, units and names of the upper table, shape and line of each version in words, no total, rank or judgement, and the arrow keys choose the drawn measurement, per FR-002, FR-005 and FR-006 (partial) (written, not run)
