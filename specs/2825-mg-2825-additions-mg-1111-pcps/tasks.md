# Tasks: One album, from the automatic run to the exported files

**Input**: design documents in this folder. **Tests**: the feature is a test; written, not run in this build phase.

## Phase 1: Setup

None: the test script and its registration exist.

## Phase 2: Foundational

None.

## Phase 3: User Story 1 - Trust the duplicate check after an automatic run (P1)

**Goal**: no pair is left out. **Independent test**: the pair part of `cli.auto_album_saves_album`.

- [X] T001 [US1] Look up the six expected pairs in the result of `studio album duplicates` in `tests/cli/studio/auto_album/auto_album_saves_album.cmake`: each once, in either order, with a verdict; doubles, unknown and missing pairs named (FR-001, FR-002)

## Phase 4: User Story 2 - Export what was checked (P1)

**Goal**: check and export speak about the same songs. **Independent test**: the export part of the same test.

- [X] T002 [US2] Compare the album revision and the song version of every track between check and export in `tests/cli/studio/auto_album/auto_album_saves_album.cmake` (FR-003)
- [X] T003 [US2] Compare the files on disk with the expected list and the command's list in `tests/cli/studio/auto_album/auto_album_saves_album.cmake` (FR-004)
- [X] T004 [US2] Add the two refused exports (complete folder, one planted file) with checksums before and after in `tests/cli/studio/auto_album/auto_album_saves_album.cmake` (FR-005)

## Phase 5: Polish

- [X] T005 Describe the new checks in the head of `tests/cli/studio/auto_album/auto_album_saves_album.cmake`
- [X] T006 Run `cli.auto_album_saves_album` (left to the final test run) (FR-006) (met: it passed in the gate on 2545c2dbc6, judged by the independent reader 2026-12-23)

## Dependencies

T001 to T005 change one file and follow each other; T002 needs the version list of MG-3008; T006 last.

## Parallel example

None: one file.

## Implementation strategy

Story 1, then story 2.
