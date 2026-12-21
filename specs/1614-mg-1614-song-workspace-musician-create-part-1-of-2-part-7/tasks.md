# Tasks: Try another seed for a duplicate variant

**Input**: design documents in `specs/1614-mg-1614-song-workspace-musician-create-part-1-of-2-part-7/`

**Tests**: written and compiled, not run; every run is deferred to the final test run.

## Phase 1: Setup

- [X] T001 Register `backlog.cap_0223.ac07_duplicate_take_try_another_seed` for the slot `tryAnotherSeed` in the CMake list
  of the window tests under tests/

## Phase 2: User Story 1 - Replace a wasted variant (P1)

**Independent test**: planted duplicate, use the action, other notes and another seed; earlier job unchanged.

- [X] T002 [US1] Write the slot `tryAnotherSeed` in tests/gui/test_variant_generation_panel.cpp (SC-001, SC-004, FR-001, FR-009)
- [X] T003 [US1] Add the button, the unused seed, the request and the comparison to src/gui/variant_generation_panel.h and .cpp
  (FR-001 to FR-004, FR-008, FR-009)

## Phase 3: User Story 2 - No endless or surprising retries (P1)

**Independent test**: a generator that ignores the seed stops after 3; a provider-like one is called once.

- [X] T004 [US2] Extend the slot with the two generators, read-only, another engine and a failed try (SC-002, SC-003)
- [X] T005 [US2] Add the bounded repeat and the availability rules to src/gui/variant_generation_panel.cpp (FR-005 to FR-007)

## Phase 4: Polish

- [X] T006 Compile the touched targets, warnings as errors
- [x] T007 Run the new test (run deferred to the final test run) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

T003 before T005; T002 before T004.

## Implementation Strategy

Both stories ship together.

## Phase 5: Convergence

- [X] T008 Plant a cancel during the first try and a job that ends at the largest seed in the slot `tryAnotherSeed` of tests/gui/test_variant_generation_panel.cpp per FR-005, spec Edge Cases (partial: both are in the code, neither was in a test)

## Phase 6: Convergence

- [X] T009 Assert the tracks and engine of the job and the limits shown in the window for the new variant in the slot `tryAnotherSeed` of tests/gui/test_variant_generation_panel.cpp per FR-002 (partial)
- [X] T010 Plant a stored variant whose notes cannot be compared, with a store that cannot read one version again, in tests/gui/test_variant_generation_panel.cpp per FR-004 (partial)
