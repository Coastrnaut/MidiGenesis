---
description: "Task list for MG-4946: the song library finds a song of an older format where it lies"
---

# Tasks: The song library finds a song of an older format where it lies

**Input**: `specs/4946-mg-4946-library-finds-older-song/` (spec.md, plan.md, research.md, data-model.md, contracts/library-answers.md, quickstart.md)

**Tests**: required. Plants are patch files outside the repository (quickstart.md), never committed.

**Rule**: the code was written before this list. A task is ticked only from a build or test log, which its line then names.

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: backlog.mg_4946.ac01_library_finds_older_song no. 4291 Passed. "g34d" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand on 2026-12-30.

## Phase 1: Setup

- [x] T001 (gate 32; g34d) Register `backlog.mg_4946.ac01_library_finds_older_song` in `tests/cli/CMakeLists.txt`

## Phase 2: Foundational

- [x] T002 (gate 32; g34d) Read identity and title ("from the one song record; none: the song is unreadable"), versions and branches ("the number of all stored ones"), position ("the highest version number; 0 without a version") and last change ("the newest version's time; empty without a version") of an older song in one query in `src/workspace_qt/sqlite_store.cpp` and `include/midigenesis/workspace_qt/sqlite_store.h` (FR-001, FR-003)
- [x] T003 (gate 32; g34d) Use it in the library's one look at a song, once more after an upgrade meanwhile, in `src/cli_ws/ws_cli.cpp` (FR-001)

## Phase 3: User Story 1 - The library keeps pointing to the person's song (P1, MVP)

**Goal**: "found" at the remembered place. **Independent test**: `ctest -R mg_4946`

- [ ] T004 [US1] Test `libraryFindsOlderSong` in `tests/cli/ws_provider/test_mg4909_older_format.cpp`: oldest and newest older format, found alone and beside a copy, another older song at that place refused. Plant p1 turns it red
- [x] T005 (gate 32; g34d) [US1] Take the identity at the remembered place from the same look in `src/cli_ws/ws_cli.cpp` (FR-002)

## Phase 4: User Story 2 - The library lists an older song like any other (P1)

**Goal**: the same entry as in the current format. **Independent test**: `ctest -R mg_4946`

- [ ] T006 [US2] The same test compares the six facts of the entry and the folder in `tests/cli/ws_provider/test_mg4909_older_format.cpp` (SC-002, SC-003). Plant p2 turns it red

## Phase 5: Polish

- [x] T007 (text: docs/cli/README.md:5164; g34d; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) [P] One line in the section on the song library in `docs/cli/README.md` (FR-004)
- [x] T008 (gate 32; g34d) Build the targets of `quickstart.md` and run its test selection green
- [ ] T009 Run the two plants of `quickstart.md` and record the red test of each (SC-004)

## Dependencies

T002, then T003, before both stories. US1 and US2 are independent of each other. T008 before T009.
Parallel: T007 at any time.

## Implementation strategy

US1 and US2 join together; both come from T002 and T003.
