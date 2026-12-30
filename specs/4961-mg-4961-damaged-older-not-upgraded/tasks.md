---
description: "Task list for MG-4961: a damaged song of an older format is not upgraded by a command"
---

# Tasks: A damaged song of an older format is not upgraded by a command

**Input**: `specs/4961-mg-4961-damaged-older-not-upgraded/` (spec.md, plan.md, research.md, data-model.md, contracts/refusal-and-export.md, quickstart.md)

**Tests**: required. Plants are patch files outside the repository (quickstart.md), never committed.

**Rule**: the code was written before this list. A task is ticked only from a build or test log, which its line then names.

## Phase 1: Setup

- [ ] T001 Register `backlog.mg_4961.ac01` to `ac06` in `tests/cli/CMakeLists.txt`

## Phase 2: Foundational

- [ ] T002 Add the choice "check before the upgrade" to the options of the song file's open in `include/midigenesis/workspace_qt/sqlite_store.h` (FR-001)

## Phase 3: User Story 1 - A command leaves a damaged older song alone (P1, MVP)

**Goal**: the refusal comes before any change. **Independent test**: `ctest -R mg_4961.ac01`

- [ ] T003 [US1] Test `damagedIsNotUpgraded` in `tests/cli/ws_provider/test_mg4909_older_format.cpp`: oldest and newest older format, a damaged object and a broken date, three writing commands; exit 5, the finding, the restore, the same bytes, no safety copy. Plant p1 turns it red
- [ ] T004 [US1] Run the check after the comparison of the recorded steps and before the safety copy, and refuse with `ws.health.corrupt` and at most three findings, in `src/workspace_qt/sqlite_store.cpp` (FR-001, FR-002, FR-003)
- [ ] T014 [US1] Tests `damagedKeepsJournal` and `leftRollbackJournalIsHealed` in `tests/cli/ws_provider/test_mg4909_older_format.cpp`: the song file and its `-wal` keep their bytes; a left rollback journal is still healed by a writing command. Plants p5 and p6 turn them red (FR-002)
- [ ] T015 [US1] Look at the song through a read-only connection before the writing open in `src/workspace_qt/sqlite_store.cpp` (FR-001, FR-002)
- [ ] T005 [US1] Ask for the check in both writable opens in `src/workspace_qt/project_lock.cpp` (FR-001)

## Phase 4: User Story 2 - What is still readable can be taken out (P1)

**Goal**: an export without an upgrade of the song. **Independent test**: `ctest -R mg_4961.ac01`

- [ ] T006 [US2] In the same test: the current version of the damaged song has the healthy song's score fingerprint; the damaged version exits 5 and writes no file. Plant p2 turns it red
- [ ] T013 [US2] Test `exportCopyIsRemoved` in `tests/cli/ws_provider/test_mg4909_older_format.cpp`: one good and three failing exports leave the temporary folder empty, and without that folder no copy is made in the song's. Plants p3 and p4 turn it red (FR-004)
- [ ] T016 [US2] Test `exportReadsAroundDamage` in the same file: a destroyed page of an old object and a broken link, oldest and newest older format; the exported current version has the healthy fingerprint. Plant p7 turns it red (FR-004)
- [ ] T018 [US2] Test `writeProtectedIsExported` in the same file: the export of a write-protected older song works and the song keeps its bytes and its protection. Plant p8 turns it red (FR-004)
- [ ] T019 [US2] Clear the write protection of the scratch copy in `src/cli_ws/studio_host.cpp` (FR-004)
- [ ] T017 [US2] Make no safety copy when the scratch copy is upgraded, in `src/cli_ws/studio_host.cpp` and `src/workspace_qt/sqlite_store.cpp` (FR-004)
- [ ] T007 [US2] Make the dry run's scratch copy a function of its own, "never inside the song folder" and "removed when the export ends", in `src/cli_ws/studio_host.cpp` and `src/cli_ws/studio_host.h` (FR-004)
- [ ] T008 [US2] Read an older song from that copy in the export of `src/cli_ws/ws_cli.cpp` (FR-004, FR-005)

## Phase 5: Polish

- [ ] T009 [P] Describe the refusal and the export in `docs/cli/README.md` (FR-006) and in the restore procedure of `docs/architecture/README.md`
- [ ] T010 Build the targets of `quickstart.md` and run its test selection green, the studio's dry run included
- [ ] T011 Run the eight plants of `quickstart.md` and record the red test of each (SC-004)
- [ ] T012 Time the first `midigenesis_ws backup` of an older song of 1 GB by hand (SC-003)

## Dependencies

T002 before US1. US2 is independent of US1 in the code, but US1 may not join without it. T010 before T011 and T012.
Parallel: US2 with US1; T009 at any time.

## Implementation strategy

US1 and US2 join together: US1 alone would take away the last way to the music of a damaged song without a backup.
