# Tasks: Song length and metre on the command line (MG-1395)

**Input**: spec.md, plan.md, contracts/generate.md. The acceptance text asks for a test.

## Phase 1: User Story 1 - exact length and metre (P1)

- [X] T001 [US1] Optional `totalBars` in include/midigenesis/generators/song.h and the fit of the sections in src/generators/song.cpp (FR-001, FR-003, FR-006)
- [X] T002 [US1] `totalBars` in the saved settings, written only when stated: src/export/package.cpp (FR-005)
- [X] T003 [US1] Options `--bars` and `--meter` in src/cli/main.cpp (FR-001, FR-002)

## Phase 2: User Story 2 - refusals (P1)

- [X] T004 [US2] Range errors `song.bad_length` and `song.bad_meter` with exit 5 and their code, before any file is written: src/generators/song.cpp, src/cli/main.cpp (FR-004)

## Phase 3: Test

- [X] T005 tests/cli/generate_length_metre.cmake (`cli.generate.length_and_metre`): 48 bars in 3/4 for 3 presets, inline form, settings, refusals without files (SC-001, SC-002)
- [x] T006 Run the test and the recorded song hashes (run deferred to the final test run) (SC-003) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005.

## Phase 4: Convergence (a test for each half)

- [x] T007 cli.generate.length_and_metre: the sections stay in order with their share of the length and at least one bar each, lengths of one bar per section and of 2048 bars, the metres 1/1, 7/16 and 64/64, refusals of 0/4 and 3/128, and a saved song with length and metre, per FR-001, FR-002, FR-003, FR-004 and FR-005 (partial) (written, not run)
