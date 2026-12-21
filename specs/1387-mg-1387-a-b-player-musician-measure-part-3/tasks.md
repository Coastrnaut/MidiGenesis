# Tasks: Hear two versions at the same loudness

**Input**: design documents in this folder. **Tests**: asked for by the acceptance text; written and compiled, not run in this
build phase.

## Phase 1: Setup

- [X] T001 Register `cli.render.ab_loudness_match` in `tests/generators/CMakeLists.txt`

## Phase 2: Foundational

- [X] T002 Declare the preview pair in `include/midigenesis/export/ab_loudness.h`

## Phase 3: User Story 1 - Compare two versions fairly (P1)

**Goal**: a pair at one loudness with its gains shown. **Independent test**: `cli.render.ab_loudness_match`.

- [X] T003 [US1] Write `tests/core_standalone/render_ab_loudness_check.cpp` and `tests/cmake/render_ab_loudness.cmake`: matched files within 0.5 LU measured again, gain on the louder side only, gains shown, matching off gives 0.00 dB and plain bytes, material on which average level differs by more than 2 dB, silent side refused with nothing written, usage refusals
- [X] T004 [US1] Implement `matchAbLoudness` in `src/export/ab_loudness.cpp` ("at most one gain differs from 0", "`matched` implies `differenceLu` at most 0.5") (FR-002, FR-003, FR-005, FR-006)
- [X] T005 [US1] Implement writing both files or none in `src/export/ab_loudness.cpp` (FR-008)
- [X] T006 [US1] Add `--ab`, `--out-b` and `--match-loudness` to `render` in `src/cli/main.cpp` with the output of contracts/render-ab.md (FR-001, FR-004)

## Phase 4: Polish

- [X] T007 [P] Describe the options in `docs/cli/README.md`
- [X] T008 Add rows to `tests/test-audit.tsv` and `docs/lab/engineering/gates/core-step-dropped-tests.tsv`
- [X] T009 Compile `midigenesis` and `mg_core_tests` without warnings
- [x] T010 Run `cli.render.ab_loudness_match` and the existing render tests (left to the final test run) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)
- [X] T011 [US1] Refuse an output that is no ordinary file or whose working name is taken, and say where an earlier file is when it cannot be put back, in `src/export/ab_loudness.cpp`, with tests (FR-008, contracts/render-ab.md)

## Dependencies

T002 before T003 and T004; T003 before T004; T004 before T005; T005 before T006; T009 after all code; T010 last.

## Parallel example

T007 touches a document only.

## Implementation strategy

One story; the studio panel follows in the work item that owns it.
