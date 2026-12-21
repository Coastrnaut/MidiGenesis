# Tasks: Loop a passage with one lead-in, and try it in another key

**Input**: design documents in this folder. **Tests**: asked for by the acceptance text; written and compiled, not run in this
build phase.

## Phase 1: Setup

- [X] T001 Register `core.loop_region.lead_in_first_pass_and_transpose` in `tests/candidate_comparison.cmake`

## Phase 2: Foundational

- [X] T002 Declare `LoopPass`, `planLoopPasses` and `transposedAudition` in `include/midigenesis/core/loop_region.h`

## Phase 3: User Story 1 - Loop without hearing the lead-in again (P1)

**Goal**: one lead-in. **Independent test**: the pass part of `core.loop_region.lead_in_first_pass_and_transpose`.

- [X] T003 [US1] Write the pass checks in `tests/core_standalone/loop_region_passes_check.cpp` with hand-written ticks across a tempo and a metre change, and the rendered loop compared pass by pass
- [X] T004 [US1] Implement `planLoopPasses` in `src/core/loop_region.cpp` ("pass 1 starts at the lead-in start, every other pass at the region start; all end at the lead-out end") (FR-001)
- [X] T005 [US1] Implement `renderLoopAudition` in `include/midigenesis/export/loop_audition.h` and `src/export/loop_audition.cpp` (FR-001, FR-004, FR-006)

## Phase 4: User Story 2 - Try the passage in another key (P1)

**Goal**: a transposed audition without an edit. **Independent test**: the transposition part of the same test.

- [X] T006 [US2] Write the transposition checks in `tests/core_standalone/loop_region_passes_check.cpp`: region notes shifted, lead-in, lead-out and drums not, song bytes unchanged, range and limit refusals, shift 0 equal
- [X] T007 [US2] Implement `transposedAudition` in `src/core/loop_region.cpp` ("only its pitch changes") (FR-002..FR-005)
- [X] T008 [US2] Add `--loop-bars`, `--lead-in`, `--lead-out`, `--passes` and `--transpose` to `render` in `src/cli/main.cpp` (FR-006, FR-007)

## Phase 5: Polish

- [X] T009 [P] Describe the options in `docs/cli/README.md`
- [X] T010 Add a row to `tests/test-audit.tsv`
- [X] T011 Compile `midigenesis` and `mg_core_tests` without warnings
- [x] T012 Run `core.loop_region.lead_in_first_pass_and_transpose` and `core.loop_region` (left to the final test run) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

T002 before T003..T007; T003 before T004; T004 before T005; T006 before T007; T005 and T007 before T008; T011 after all code; T012
last.

## Parallel example

T004 and T007 are in one file and follow each other; T009 is independent.

## Implementation strategy

Story 1, then story 2; the command needs both.

## Phase 6: Convergence

- [X] T013 Refuse an output that names the input file in the loop audition of `src/cli/main.cpp` per FR-004 (missing)
- [X] T014 Add a test of the command itself (passes shown, length, refusals, input unchanged) as `cli.render.loop_audition` in `tests/generators/CMakeLists.txt` per FR-006 (partial)
