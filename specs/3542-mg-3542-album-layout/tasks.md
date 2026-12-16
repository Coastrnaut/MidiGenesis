# Tasks: Album layout

**Input**: design documents in this folder. **Tests**: written and compiled, not run in this build phase.

## Phase 1: Setup

No setup task: new source files are found by the build.

## Phase 2: Foundational

None: it builds on the lane export.

## Phase 3: User Story 1 - Export the album

**Independent test**: the first task of this phase.

- [X] T001 [US1] Write `tests/cmake/lanes_album.cmake` (`cli.lanes.album`): three songs, same lanes, names, an unreadable song, existing files (FR-001, FR-002, FR-005, FR-006)
- [X] T002 [US1] Implement `lanes album` in `src/cli/lanes_cli.cpp` (FR-001, FR-002, FR-005, FR-006)

## Phase 4: User Story 2 - The album remembers its layout

**Independent test**: the first task of this phase.

- [X] T003 [US2] Write `tests/core_standalone/album_lane_layout_check.cpp` (`core.album_lane_layout`): stored, removed, invalid, bytes without it (FR-003, FR-004)
- [X] T004 [US2] Add the optional field in `include/midigenesis/composer/album.h` and `src/composer/album.cpp`, and the two album commands in `src/cli/studio/studio_album_export.cpp` (FR-003, FR-004)

## Phase 5: Polish

- [X] T005 Describe it in `docs/cli/README.md` and `docs/lab/reference/production/lane-layouts.md`
- [X] T006 Add rows to `tests/test-audit.tsv` and `docs/lab/engineering/gates/core-step-dropped-tests.tsv`
- [X] T007 Compile `midigenesis`, `mg_core_tests` without warnings
- [x] T008 Run the new tests (left to the final test run) _[ran: cli.lanes.album, core.album_lane_layout Passed in gate 4 (MG-1000 run 20261215T024320Z, f9c3f0e7d) and gate 6 (MG-1000 run 20261215T072418Z, 9deed70b4) test-product.log; ticked by the ledger helper after checking both logs]_
- [X] T009 Second read: channels from the layout only, one report line and `--assign` for a name on different lanes, 999 songs, files that could not be removed are named, the studio options reach the commands (FR-002, FR-005, FR-007, FR-008)

## Dependencies

The stories follow in order. Within a story the test is written before the code. It needs MG-3540.

## Parallel example

The document can be written beside the code.

## Implementation strategy

User Story 1 is useful alone and comes first.
