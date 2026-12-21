# Tasks: Error rates of the motif detectors on planted songs

**Input**: Design documents from `specs/2644-mg-2644-extends-mg-675-planted-transform-suite/`

**Tests**: asked for by the spec (FR-012 and the acceptance text of the ledger).

## Phase 1: Setup

- [ ] T001 Register `planted_rates_check` and `backlog.r8_371.ac01` to `ac04` in `tests/core/CMakeLists.txt`

## Phase 2: Foundational

- [ ] T002 Declare detectors, findings, rates and the four functions in `include/midigenesis/analysis/planted_rates.h`

## Phase 3: User Story 2 - The label names exactly the changed events (P1)

**Goal**: labels can be trusted. **Independent test**: `backlog.r8_371.ac02`.

- [ ] T003 [US2] Compare every label of the 24 songs (seven transforms, five fault classes) and planted label errors (start,
  pitch, part, named twice, left out) in `tests/r6/transforms/planted_rates_check.cpp`
- [ ] T004 [US2] Write `labelEventProblems` in `src/analysis/planted_rates.cpp` (FR-004)

## Phase 4: User Story 1 - How often is a detector right and wrong (P1)

**Goal**: recall and false-positive rates with intervals. **Independent test**: `backlog.r8_371.ac01`.

- [ ] T005 [US1] Compare a fresh report with `tests/r6/transforms/detector-rates.json`; the "always" and "never" detectors; the
  sums of SC-001, in `tests/r6/transforms/planted_rates_check.cpp`
- [ ] T006 [US1] Write the detectors as functions and the transform rows ("`rate`, `low`, `high` null when `n` is 0", "0 <= hits
  <= n") with the counts per song in `src/analysis/planted_rates.cpp` (FR-001, FR-002, FR-003, FR-007)

## Phase 5: User Story 4 - Key and tempo changes move with their section (P1)

**Goal**: a reordered plan keeps each section's tempo, metre and key. **Independent test**: `backlog.r8_371.ac04`.

- [ ] T007 [US4] Compile a plan before and after reordering and compare tempo, metre and key per section; undo; a plan
  reordered the old way; plans without later changes, in `tests/r6/transforms/planted_rates_check.cpp`
- [ ] T008 [US4] Move tempo and metre statements in `reorderSections` and use the same rule in the declared-change check in
  `src/analysis/metamorphic_relations.cpp` (FR-008 to FR-011)

## Phase 6: User Story 3 - All voices, and a calibration that does not trust the detector (P2)

**Goal**: coverage by voice and the share of findings that hold. **Independent test**: `backlog.r8_371.ac03`.

- [ ] T009 [US3] Plant one passage in the top, middle and lowest voice of a part; judge true and changed findings, in
  `tests/r6/transforms/planted_rates_check.cpp`
- [ ] T010 [US3] Write `findingHolds`, the voice rows and the finding rows in `src/analysis/planted_rates.cpp` (FR-005, FR-006)

## Phase 7: Polish

- [ ] T011 Write the report `tests/r6/transforms/detector-rates.json` and explain it in `tests/r6/transforms/README.md` (FR-012)
- [ ] T012 Run the tests of MG-675, 680, 681, 687 and 707, plant one fault per story and record the results in
  `specs/2644-mg-2644-extends-mg-675-planted-transform-suite/analysis.md`

## Dependencies

T001 and T002 first. The stories 2 and 4 do not depend on others. T010 needs T006. T011 after T010. T012 last.

## Parallel example

T008 is in another file than T004 and T006.

## Implementation strategy

Labels first, because the rates count against them; then the rates, the section reorder and the calibration.
