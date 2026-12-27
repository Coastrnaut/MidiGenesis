# Tasks: The album loop's palette, motif and order checks are proven

**Input**: design documents in this folder. **Tests**: the feature is mostly a test; written, not run in this build phase.

## Phase 1: Setup

None: the test program and its registration exist.

## Phase 2: Foundational

- [X] T001 Add a helper to `tests/r6/autonomy/album/auto_album_loop_check.cpp` that compiles the plans and lists the programs of their pitched parts, and one that looks for a row of steps in consecutive notes (FR-003)

## Phase 3: User Story 1 - An album that keeps its plan is called satisfied (P1)

**Goal**: 11 of 11 items true. **Independent test**: the good plan in `core.r6_auto_album_loop`.

- [X] T002 [US1] Add the good plan, run twice, to `tests/r6/autonomy/album/auto_album_loop_check.cpp` (FR-001, FR-004, FR-006)

## Phase 4: User Story 2 - An album that misses its plan is not called satisfied (P1)

**Goal**: exactly 5 items false. **Independent test**: the bad plan in the same test.

- [X] T003 [US2] Add the bad plan to `tests/r6/autonomy/album/auto_album_loop_check.cpp` (FR-002, FR-004)

## Phase 5: User Story 3 - The order percentile is a measurement (P2)

**Goal**: the recorded value is there and right. **Independent test**: the percentile part of the same test.

- [X] T004 [US3] Read the percentile of the album's own order in `src/composer/autonomous_album.cpp` (FR-005)
- [X] T005 [US3] Compare it with a new computation in `tests/r6/autonomy/album/auto_album_loop_check.cpp`, and check that no item is about the order (FR-005)

## Phase 6: Polish

- [X] T006 Describe the new cases in the head of `tests/r6/autonomy/album/auto_album_loop_check.cpp`; the old cases stay (FR-007)
- [X] T007 Compile the check's target `r6_auto_album_loop_check` (linking `mg_core_tests` is left to the full build)
- [X] T008 Run `core.r6_auto_album_loop` (left to the final test run) (FR-001 to FR-007) (met: it passed in the gate on 2545c2dbc6, judged by the independent reader 2026-12-23)

## Dependencies

T001 before T002 and T003; T004 before T005; T007 after all code; T008 last.

## Parallel example

T004 can be done beside T001 to T003 (another file).

## Implementation strategy

Story 1, then story 2, then story 3.
