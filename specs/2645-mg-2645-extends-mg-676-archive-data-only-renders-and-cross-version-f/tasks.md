# Tasks: Check a song archive on any computer

**Input**: Design documents from `specs/2645-mg-2645-extends-mg-676-archive-data-only-renders-and-cross-version-f/`

**Tests**: asked for by the spec (FR-010 and the acceptance text of the ledger).

## Phase 1: Setup

- [ ] T001 Register the test program and `backlog.r8_372.ac01` to `ac05` in `tests/core/CMakeLists.txt`

## Phase 2: Foundational

- [ ] T002 Declare the loss list, the origin and the check in `include/midigenesis/workspace/archive_check.h`; add the optional
  `writtenBy` and `takes` to `ArchiveManifest` in `include/midigenesis/workspace/archive.h` and `src/workspace/archive.cpp`

## Phase 3: User Story 2 - A damaged or too new archive is refused by name (P1)

**Goal**: the refusal says which file or which versions. **Independent test**: `backlog.r8_372.ac03` and `ac05`.

- [ ] T003 [US2] Replace every listed file in turn and raise the three versions, in
  `tests/core/r6_archive/archive_check_check.cpp`
- [ ] T004 [US2] Name the file in `ws.archive.hash` and refuse other formats with `ws.archive.version` in `src/workspace/archive.cpp`; both
  versions in `ws.restore.schema` in `src/workspace/archive_import.cpp` (FR-004, FR-005)

## Phase 4: User Story 3 - Every take opens from its plain files (P1)

**Goal**: notes and loss list agree with the files. **Independent test**: `backlog.r8_372.ac02` and `ac04`.

- [ ] T005 [US3] Count and compare with the test's own MIDI reader; a changed count; a changed note with fitting checksums, in
  `tests/core/r6_archive/archive_check_check.cpp`
- [ ] T006 [US3] Write the loss list ("`fate` is `carried`, `changed` or `left_out`"; the 17 kinds of the data model) in
  `src/workspace/archive_check.cpp` and store it at export in `src/workspace/archive.cpp` (FR-002, FR-007)
- [ ] T007 [US3] Compare both files with the kept version and name the first difference in `src/workspace/archive_check.cpp`
  (FR-006)

## Phase 5: User Story 4 - Every version comes back (P2)

**Goal**: all versions are compared after a restore. **Independent test**: `backlog.r8_372.ac05`.

- [ ] T008 [US4] Restore, compare the music of every version and replay each branch in `src/workspace/archive_check.cpp`
  (FR-008); test in `tests/core/r6_archive/archive_check_check.cpp`

## Phase 6: User Story 1 - Is this archive the whole song, here? (P1)

**Goal**: one command answers. **Independent test**: `backlog.r8_372.ac01`.

- [ ] T009 [US1] Write and check in separate program runs, archive unchanged, no temporary folder left, exit codes, in
  `tests/core/r6_archive/check_archive_cli.cmake`
- [ ] T010 [US1] Add `check-archive` to `src/cli_ws/ws_cli.cpp` (FR-001, FR-003)
- [ ] T011 [US1] Write `tests/fixtures/r6/archive/takes-01.mgarchive` once and describe it in
  `tests/fixtures/r6/archive/README.md`; check both kept archives in `ac01` (FR-009, FR-010)

## Phase 7: Polish

- [ ] T012 Update `docs/guides/professional.md`, the interface index and the gate's lists of dropped tests
- [ ] T013 Run the archive, restore and backup tests, plant one fault per story and record the results in
  `specs/2645-mg-2645-extends-mg-676-archive-data-only-renders-and-cross-version-f/analysis.md`

## Dependencies

T001 and T002 first. T007 needs T006. T010 needs T007 and T008. T011 needs T010. T013 last.

## Parallel example

T004 (archive.cpp, archive_import.cpp) and T006 (archive_check.cpp) are in different files until T006 stores the list.

## Implementation strategy

Refusals and the loss list first; the command is thin and comes last, when everything it reports exists.
