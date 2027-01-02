---
description: "Task list for MG-4921: an archive never says it is complete while something is left out"
---

# Tasks: An archive never says it is complete while something is left out

**Input**: `specs/4921-mg-4921-archive-names-what-is-missing/` (spec.md, plan.md, research.md, data-model.md, contracts/left-out.md)

**Tests**: required. Plants are patches in `C:/GIT/MidiGenesis-tmp/w-4754/` and are never committed.

## Phase 1: Setup

- [ ] T001 Start from `c4f3744e99` on the branch `feat/mg-4921-archive-names-what-is-missing`

## Phase 2: Foundational

- [ ] T002 Move `ImportLimits`, `kMaxRenderedHeads` and `kMaxRenderEntryBytes` into the new `include/midigenesis/workspace/archive_limits.h`, add `maxRenderBytes`, and read them from there in `src/workspace/` (FR-008)

## Phase 3: User Story 1 - the main version is readable, and the rest is named (P1, MVP)

**Goal**: FR-001, FR-002, FR-004, FR-007, FR-009. **Independent test**: `ctest -R "core.r6_archive|backlog.mg_4921|backlog.r8_372"`

- [ ] T003 [P] [US1] `tests/core/r6_archive/r6_archive_checks.h`: with room for one copy `main` gets it and the others are returned with `room`; with a small size limit they are returned with `size` and take no place
- [ ] T004 [P] [US1] `tests/core/r6_archive/archive_check_check.cpp` mode `left_out`, registered as `backlog.mg_4921.left_out`: 70 branches, `main` has files, 6 names in the report and in the check, no problem, all 70 after an import; an archive without copies; 64 branches name nothing
- [ ] T005 [US1] `src/workspace/archive_renders.cpp`: `main` first; the size limit before the analysis; `withoutCopy`; `headsWithoutCopyLines` (at most 10 names)
- [ ] T006 [US1] `src/workspace/archive.cpp`: `ArchiveReport::withoutCopy`
- [ ] T007 [US1] `src/workspace/archive_check.cpp`: `without_readable_copy` and `not_established`; `src/cli_ws/ws_cli.cpp`: the first line of `check-archive`

## Phase 4: User Story 2 - an archive that was called checked can be opened (P1)

**Goal**: FR-006, FR-008. **Independent test**: `ctest -R "backlog.mg_4921.limits"`

- [ ] T008 [P] [US2] `tests/core/r6_archive/archive_check_check.cpp` mode `limits`, registered as `backlog.mg_4921.limits`: each limit exactly met passes the export and the import; one below refuses, names the part and both numbers, and leaves an earlier archive, the song and the folder unchanged; a copy above its limit is left out and the check passes
- [ ] T009 [US2] `src/workspace/archive_import.cpp`: `archiveEntryLimit`, used by `validateArchiveEntries`
- [ ] T010 [US2] `src/workspace/archive.cpp`: refuse a part above its limit before packing (`ws.archive.too_large`); run the import's checks on the partial file before it gets its name

## Phase 5: User Story 3 - every route says the same (P2)

**Goal**: FR-003, FR-005. **Independent test**: `ctest -R "test_ws_cli_backup|test_studio_backup"`

- [ ] T011 [P] [US3] `tests/workspace_qt/test_ws_cli_backup.cpp`: 70 branches through `export`, `studio export --format archive` and `check-archive`, as text and as JSON
- [ ] T012 [P] [US3] `tests/gui/test_studio_backup.cpp`: the status line names all three kinds and, with 70 branches, the branches without copies
- [ ] T013 [US3] `kArchiveLeftOut` in `include/midigenesis/workspace/archive.h`; print it and the branches in `src/cli_ws/ws_cli.cpp`, `src/cli/studio/studio_album_export.cpp` and `src/gui/mainwindow.cpp`

## Phase 6: Polish

- [ ] T014 [P] Say it in the `export` and `check-archive` rows of `docs/cli/README.md`
- [ ] T015 Run the plants `P4921-1-newest-first`, `P4921-2-silent-export`, `P4921-3-no-import-check` and `P4921-4-check-says-whole` (each red), then all archive tests (SC-004, SC-005)

## Dependencies

T001 → T002 → T005 → T006 → T007; T002 → T009 → T010; T006 → T013. US2 needs nothing of US1 except T002.

## Parallel example

T003, T011 and T012 change different files; T004 and T008 share one file.

## Implementation strategy

US1 alone already keeps `main` readable and names the rest in the library and the check; US2 and US3 follow.
