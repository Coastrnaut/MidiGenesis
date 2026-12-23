# Tasks: The album duplicate alert names what it compared

**Input**: design documents in this folder. **Tests**: asked for by the acceptance text; written, not run in this build phase.

## Phase 1: Setup

None: the command and its registered test exist.

## Phase 2: Foundational

- [X] T001 Add the `alert_gaps` function (what an alert lacks, one line per gap) to `tests/r6/autonomy/album_duplicates/r6_album_duplicates.cmake` (FR-007)

## Phase 3: User Story 1 - Know which versions an alert is about (P1)

**Goal**: one named version per track. **Independent test**: the version part of `cli.r6_album_duplicates`.

- [X] T002 [US1] Write the cases in `tests/r6/autonomy/album_duplicates/r6_album_duplicates.cmake`: rows equal to what `add-track` reported, one edited song changes one version, two tracks on one branch, a track without a song, too few songs
- [X] T003 [US1] Add `tracks` in `src/cli/studio/studio_album_duplicates.cpp` ("one row per album track, in album order; branch and song_revision come from one read; both are null or neither is") (FR-001..FR-004)
- [X] T004 [US1] Name `tracks` in the published result description in `src/cli/studio/studio_album_duplicates.cpp` and in `tests/resources/generated/reference/cli/command-catalog.md` (FR-006)

## Phase 4: User Story 2 - See what was left out and how firm the limits are (P1)

**Goal**: exempted uses and limit status can't go missing unnoticed. **Independent test**: the planted part of `cli.r6_album_duplicates`.

- [X] T005 [US2] Write the accepted alert and the planted incomplete ones in `tests/r6/autonomy/album_duplicates/r6_album_duplicates.cmake` (FR-005, FR-007)

## Phase 5: Polish

- [X] T006 [P] Describe the completeness check in `tests/r6/autonomy/album_duplicates/README.md`
- [X] T007 Compile `midigenesis_ws` without warnings
- [X] T008 Run `cli.r6_album_duplicates` and the command catalogue check (left to the final test run) (met: cli.r6_album_duplicates, governance.r6_cli_reference_complete and governance.r6_cli_reference_deterministic passed in the gate on 2545c2dbc6, judged by the independent reader 2026-12-23)

## Dependencies

T001 before T002 and T005; T003 before T004; T007 after T003 and T004; T008 last.

## Parallel example

T006 touches its own file.

## Implementation strategy

Story 1 adds the fact, story 2 guards all three facts.
