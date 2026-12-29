# Tasks: Compose with Claude keeps a call record when the song has no song folder

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/compose-record.md, quickstart.md

**Tests**: required. The tests of a story are written first and are red before its code. A task is marked done only with the build or test log that
shows it, named beside it.

**Paths** are relative to the repository root. The window cases are slots of tests/gui/test_mg5309_compose_record.cpp and have CTest names
`backlog.mg_5309.<slot in small letters>` in tests/qt/CMakeLists.txt.

## Phase 1: Setup

- [ ] T001 Merge the current origin/integ/rolling into the branch in the tree the lead names; read src/gui/mainwindow.cpp enterInSongRecord, composeWithProvider and startNewSongCount again and note moved lines in plan.md
- [ ] T002 Create tests/gui/test_mg5309_compose_record.cpp with a window without a song folder, a stand-in for Claude behind the real chain, own temporary data folder and settings, and register it in tests/qt/CMakeLists.txt with RESOURCE_LOCK qt-offscreen and TIMEOUT 300

## Phase 2: Foundation (blocks every story)

- [ ] T003 [P] Core case "songs without a song folder" in tests/core_standalone/budget_limits_check.cpp: the refusal words for requests, tokens, cost and an unknown price say "your songs without a song folder"; codes and numbers equal those of a song
- [ ] T004 Add `SongSpan::songsWithoutFolder` (default false, words only) in include/midigenesis/workspace/provider_budget.h and its words in src/workspace/provider_budget.cpp (admitSpan, admitSong)
- [ ] T005 Create src/gui/compose_record.h and src/gui/compose_record.cpp with `look()` and `ready()` per the state table in data-model.md (sign read before the store; a store without a period counts as missing); add both to src/gui/CMakeLists.txt
- [ ] T006 Add `budget()` to src/gui/compose_record.cpp: port over `OpenOnUseBudgetPort`, order lock, store, period, sign, row; own lock `ProjectLock` in compose-calls/running/<12 hex>, tried for at most 5 seconds and held by the port's shared ownership; a store that is gone after the first row is an error; `lastRefusal()`

## Phase 3: User Story 1 - The person learns that a request may have been billed (P1)

**Goal**: entered before the send; named once at the next start.

**Independent test**: `killedStudioNamesTheRequest`.

- [ ] T007 [US1] Tests in tests/gui/test_mg5309_compose_record.cpp: enteredBeforeTheSend, repairIsItsOwnRow, finishedIsNotNamed, neverSentIsNotNamed, noTextInTheRecord (marker word in request and answer, every file under compose-calls and the sign)
- [ ] T008 [US1] Tests in tests/gui/test_mg5309_compose_record.cpp: killedStudioNamesTheRequest (child process ended while the stand-in holds the answer), cutOffRequestCountsFully, namedOnce, namedAgainWhenNotClosed, tenLinesThenANumber, startsSendNothing, unattendedStartKeepsTheNotice (no box, no told mark, nothing written by the smoke test)
- [ ] T009 [US1] Bind the port in `MainWindow::enterInSongRecord` (src/gui/mainwindow.cpp) for role `generate_compose`, the way Claude and a song that isn't attached; every other role and way unchanged
- [ ] T010 [US1] Add `unfinished()` and `told()` to src/gui/compose_record.cpp: take the lock of a period with open rows, settle rows never marked as not sent, `recoverInterrupted(label)` for the rest, list uncertain rows with code `budget.interrupted` and no `compose.interrupted_told` event, remove the lock folder of an ended window after its rows were changed
- [ ] T011 [US1] Show the notice at the start in `MainWindow::launch` (src/gui/mainwindow.cpp, src/gui/mainwindow.h) after showNewSongAnswersNotKept: one box, oldest first, at most 10 lines, then the number of the others; `told()` after it is closed

## Phase 4: User Story 2 - The limits hold across restarts (P1)

**Goal**: requests, tokens and cost count in every window and after a restart.

**Independent test**: `usedLimitHoldsAfterRestart`.

- [ ] T012 [US2] Tests in tests/gui/test_mg5309_compose_record.cpp: usedLimitHoldsAfterRestart (data rows requests, tokens, cost; the refusal names the limit, the use, the time and "your songs without a song folder"), songFolderCountsAlone, folderLaterCopiesNothing, scopeTextNamesTheSharedCount
- [ ] T013 [US2] Give the port the span of `songSpanFor` with songsWithoutFolder and the `countFrom` of MG-4650 in src/gui/mainwindow.cpp
- [ ] T014 [US2] Name the shared count in `limitScopeText` (src/qt/provider_parameters.cpp)

## Phase 5: User Story 3 - Without a record nothing is sent, and there is a way on (P1)

**Goal**: no guess about an unusable record; no dead end.

**Independent test**: `newCountReplacesADamagedRecord`.

- [ ] T015 [US3] Tests in tests/gui/test_mg5309_compose_record.cpp: unwritableRecordSendsNothing, busyRecordSendsNothing, missingRecordSendsNothing, damagedRecordSendsNothing, emptiedRecordSendsNothing, newerRecordSendsNothing, startNamesTheUnusableRecord, firstRequestEverGoes, localModelGoesOn, newCountReplacesADamagedRecord, newCountRefusedChangesNothing
- [ ] T016 [US3] Ask `ready()` in `composeWithProvider` (src/gui/mainwindow.cpp) directly after the check of the kept plans' folder and before the consent question; show the refusal and end
- [ ] T017 [US3] Say `lastRefusal()` in `noteBudgetStop` (src/gui/mainwindow.cpp) for this record
- [ ] T018 [US3] Add `startNewCount(replace)` to src/gui/compose_record.cpp: rename `calls.sqlite` and its two side files to `calls.sqlite.damaged-<UTC time>`, begin a new store with period, sign and restart event; never for a newer version; a failed renaming changes nothing
- [ ] T019 [US3] Name an unusable record in the status bar at every start in `MainWindow::launch` (src/gui/mainwindow.cpp)

## Phase 6: User Story 4 - Two studios at once don't disturb each other (P2)

**Goal**: a running request is neither named nor changed; the last free request goes once.

**Independent test**: `runningStudioIsLeftAlone`.

- [ ] T020 [US4] Tests in tests/gui/test_mg5309_compose_record.cpp: runningStudioIsLeftAlone (a child process holds a request while a window starts), answerAfterAWindowClosed, lastRequestGoesOnce (two windows, 20 tries)
- [ ] T021 [US4] Close the gaps that T020 shows in src/gui/compose_record.cpp; when it is green at once, record the log and that nothing was needed

## Phase 7: User Story 5 - Start a new count works without a song folder (P2)

**Goal**: the way out that the refusal names works.

**Independent test**: `newCountWithoutAFolder`.

- [ ] T022 [US5] Tests: newCountWithoutAFolder (both pages' buttons), newCountOfASongFolderOnly in tests/gui/test_mg5309_compose_record.cpp; `newCountNoSong` in tests/gui/test_mg4650_song_limits.cpp gets the new sentence and the next request goes
- [ ] T023 [US5] Extend `MainWindow::startNewSongCount` (src/gui/mainwindow.cpp): without a song folder `startNewCount(false)`, one question with the default No when the record is missing or damaged, then this window's count; after No nothing changes
- [ ] T024 [P] [US5] The sentence beside the button and its accessible name in src/gui/provider_studio.cpp and src/gui/provider_parameters_panel.cpp

## Phase 8: Polish

- [ ] T025 [P] docs/guides/ai-composer.md: songs without a song folder share one count that goes on after a restart; a song folder has its own; the count starts at zero there
- [ ] T026 [P] docs/guides/privacy-security.md: `compose-calls` in both tables "Where copies are kept"
- [ ] T027 All owner words of C:/GIT/MidiGenesis-tmp/closeout/words-5309.md on one commit of their own; the file names every place; no test expects a word that the file doesn't hold
- [ ] T028 Planted faults of the table in plan.md as patches outside the repository, each red in its own tree, with one log
- [ ] T029 Targeted tests of quickstart.md and `ctest --preset agent-ninja-product`; name the log here
- [ ] T030 Converge by an outside reader; then the generated lists in a separate last commit

## Dependencies

- T001, T002 before everything. T004 to T006 before every story. T003 before T004.
- US1 (T007 to T011) before US2 to US5: they need the bound port of T009.
- US2, US3 and US5 change src/gui/mainwindow.cpp and are done one after the other. T018 before T023.
- T027 after all words are built. T028 to T030 last.

## Parallel examples

- T024, T025 and T026 touch different files.
- Inside a story the test task comes first; stories aren't built at the same time, because they share two files.

## Implementation strategy

The smallest useful part is US1 with US3: entered before the send, named after a crash, nothing sent without a record. US2 follows from the same port. The
feature joins only as a whole, because the refusal of US3 names the way out of US5.
