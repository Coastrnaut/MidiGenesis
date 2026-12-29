---
description: "Task list for MG-4946: the song library finds a song of an older format where it lies"
---

# Tasks: The song library finds a song of an older format where it lies

**Input**: `specs/4946-mg-4946-library-finds-older-song/` (spec.md, plan.md, research.md, data-model.md, contracts/library-answers.md, quickstart.md)

**Tests**: required. Plants are patch files outside the repository (quickstart.md), never committed.

**Rule**: the code was written before this list. A task is ticked only from a build or test log, which its line then names.

## Phase 1: Setup

- [ ] T001 Register `backlog.mg_4946.ac01_library_finds_older_song` in `tests/cli/CMakeLists.txt`

## Phase 2: Foundational

- [ ] T002 Read identity and title ("from the one song record; none: the song is unreadable"), versions and branches ("the number of all stored ones"), position ("the highest version number; 0 without a version") and last change ("the newest version's time; empty without a version") of an older song in one query in `src/workspace_qt/sqlite_store.cpp` and `include/midigenesis/workspace_qt/sqlite_store.h` (FR-001, FR-003)
- [ ] T003 Use it in the library's one look at a song, once more after an upgrade meanwhile, in `src/cli_ws/ws_cli.cpp` (FR-001)

## Phase 3: User Story 1 - The library keeps pointing to the person's song (P1, MVP)

**Goal**: "found" at the remembered place. **Independent test**: `ctest -R mg_4946`

- [ ] T004 [US1] Test `libraryFindsOlderSong` in `tests/cli/ws_provider/test_mg4909_older_format.cpp`: oldest and newest older format, found alone and beside a copy, another older song at that place refused. Plant p1 turns it red
- [ ] T005 [US1] Take the identity at the remembered place from the same look in `src/cli_ws/ws_cli.cpp` (FR-002)

## Phase 4: User Story 2 - The library lists an older song like any other (P1)

**Goal**: the same entry as in the current format. **Independent test**: `ctest -R mg_4946`

- [ ] T006 [US2] The same test compares the six facts of the entry and the folder in `tests/cli/ws_provider/test_mg4909_older_format.cpp` (SC-002, SC-003). Plant p2 turns it red

## Phase 5: Polish

- [ ] T007 [P] One line in the section on the song library in `docs/cli/README.md` (FR-004)
- [ ] T008 Build the targets of `quickstart.md` and run its test selection green
- [ ] T009 Run the two plants of `quickstart.md` and record the red test of each (SC-004)

## Dependencies

T002, then T003, before both stories. US1 and US2 are independent of each other. T008 before T009.
Parallel: T007 at any time.

## Implementation strategy

US1 and US2 join together; both come from T002 and T003.
