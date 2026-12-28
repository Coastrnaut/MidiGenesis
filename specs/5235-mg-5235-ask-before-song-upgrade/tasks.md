# Tasks: Ask before an older song is upgraded

**Input**: Design documents from `specs/5235-mg-5235-ask-before-song-upgrade/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/upgrade-question.md, quickstart.md

**Tests**: asked for in the spec (SC-001 to SC-005). They come first, in a commit of their own that builds on the code before the feature.

**Boxes**: a box is ticked only when a build or test log proves the task (TICK-RULE.md); the log and the commit are named beside it.

## Phase 1: Setup

- [x] T001 (log journal5235-test.log at 1a18cab198) Register the new test with the paths of `midigenesis_ws` and `midigenesis_ws_mcp` in `tests/qt/CMakeLists.txt`

## Phase 2: Foundational

None: every story stands alone.

## Phase 3: User Story 1 - The studio asks before it upgrades a song (Priority: P1)

**Goal**: no song file is upgraded in the studio without the person's yes.

**Independent Test**: `test_mg5235_ask_before_upgrade`, all cases but `commandLineSaysIt` and `toolServerSaysIt`.

- [x] T002 [US1] (logs red5235-test.log, journal5235-test.log at 1a18cab198) Write the studio cases in `tests/gui/test_mg5235_ask_before_upgrade.cpp`: `startWithSong`, `recentSong`, `otherSongStays`, `presentAndNewSongs`, `heldOrDamaged`, `copyFails`, `nobodyToAsk`; songs of version 10 and 11 made from the committed archive, in the test's own folder. `copyFails` is the check of FR-010. The edge cases cancel during the check and kill during the question have no case of their own: no writable opening exists before the answer (research.md R3)
- [x] T003 [US1] (log journal5235-test.log at 1a18cab198) Read the version in the read-only check and ask the decider before the writable opening in `src/gui/document.h` and `src/gui/document.cpp`; no decider means no upgrade (FR-001, FR-004 to FR-007)
- [x] T004 [US1] (log journal5235-test.log at 1a18cab198) Add the question with the texts W1 and keep the message W2 after a start in `src/gui/mainwindow.h` and `src/gui/mainwindow.cpp` (FR-002, FR-003, FR-005)
- [x] T005 [P] [US1] (log journal5235-test.log at 1a18cab198) Let the older tests that upgrade a song on purpose say yes in `tests/gui/test_mg4049_damaged_song_guard.cpp` and `tests/gui/test_restore_upgrade_copy.cpp`

## Phase 4: User Story 2 - A command says that it upgraded a song (Priority: P2)

**Goal**: one line on the error output, with the folder of the copy; output and exit codes stay.

**Independent Test**: the cases `commandLineSaysIt` and `toolServerSaysIt`, and `core.workspace_migration_safety_standalone`.

- [x] T006 [US2] (logs red5235-test.log, journal5235-test.log at 1a18cab198) Write the cases `commandLineSaysIt` and `toolServerSaysIt` in `tests/gui/test_mg5235_ask_before_upgrade.cpp`
- [x] T007 [US2] (log journal5235-test.log at 1a18cab198) Add the line W5 as `songUpgradeLine` in `include/midigenesis/workspace/migration_safety.h` and `src/workspace/migration_safety.cpp`, with a check in `tests/core_standalone/workspace_migration_safety_check.cpp`
- [x] T008 [US2] (log journal5235-test.log at 1a18cab198) Print it after an opening that upgraded the song in `src/cli_ws/ws_cli.cpp`, `src/cli_ws/studio_host.cpp` and `src/cli_ws/mcp_main.cpp` (FR-008)

## Phase 5: User Story 3 - The way back (Priority: P3)

**Goal**: the guide leads back into the older program.

**Independent Test**: an outside reader follows the section; the docs checks of the build pass.

- [x] T009 [P] [US3] (outside reader's report `C:/GIT/MidiGenesis-tmp/closeout/judge-5235-t009.md`, second look at 167224fa36) Write the section W6 in `docs/guides/troubleshooting.md` and correct "Schema upgrades" in `docs/architecture/README.md`; name the line in `docs/cli/README.md` (FR-009)

## Phase 6: Polish

- [x] T010 Run the tests of quickstart.md on the commit with only the tests; the named cases must fail (SC-005) (log `C:/GIT/MidiGenesis-tmp/join-r2/g9/red5235-test.log`, run at 0d901dec82: the seven named cases fail, the other two pass)
- [x] T011 (log journal5235-test.log at 1a18cab198, 30 of 30) Run the tests of `specs/5235-mg-5235-ask-before-song-upgrade/quickstart.md` on the finished commit; all must pass
- [x] T012 (log journal5235-last.log at 1a18cab198) Test a song left with its journal by a crash in `tests/gui/test_mg5235_ask_before_upgrade.cpp`: `leftoverJournal` (Don't open, nobody to ask: song file and journal unchanged) and `leftoverJournalUpgraded` (the journal's change is in the song and in the copy); before T011

## Dependencies

T001 before T002 and T006. T002 before T003 and T004. T006 before T007 and T008. T005 needs T003. T010 needs T001, T002 and T006; T011 needs all.

**Parallel**: T009 beside everything; T007 beside T003.

## Implementation Strategy

Story 1 alone closes the silent upgrade in the studio (T001 to T005). Stories 2 and 3 can follow.
