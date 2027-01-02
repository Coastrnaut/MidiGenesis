# Tasks: Compose with Claude keeps a call record when the song has no song folder

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/compose-record.md, quickstart.md

**Tests**: required. The tests of a story are written first and are red before its code. A task is marked done only with the build or test log that
shows it, named beside it.

**Paths** are relative to the repository root. The window cases are slots of tests/gui/test_mg5309_compose_record.cpp and have CTest names
`backlog.mg_5309.<slot in small letters>` in tests/qt/CMakeLists.txt.

**Ticks**: by hand, from the outside reader's report of 2026-12-28 on 2cbffcdf18 (closeout/converge-5309-code.md, question 4), here "reader". The logs are
slot4-next/g15-<name>-test.log. The later new tests are T033.

## Phase 1: Setup

- [x] T001 (by reading: merge ba65ad1738, the note in plan.md) Merge the current main (2294b190e9, gate 14's tip and its ledger commits, which holds the base b8af58b861 of origin/integ/rolling; merge ba65ad1738) into the branch; read src/gui/mainwindow.cpp enterInSongRecord, composeWithProvider and startNewSongCount again and note moved lines in plan.md
- [x] T002 (reader; log final) Create tests/gui/test_mg5309_compose_record.cpp with a window without a song folder, a stand-in for Claude behind the real chain, own temporary data folder and settings; the address of the connection is one on the internet that is never reached, as `paidAddress` in tests/gui/test_mg4650_song_limits.cpp, because the chain applies the limits only to such an address (src/qt/provider_factory.cpp:428); register it in tests/qt/CMakeLists.txt with RESOURCE_LOCK qt-offscreen and TIMEOUT 300

## Phase 2: Foundation (blocks every story)

- [x] T003 [P] (reader; red in log redB at 351ebda2ab, green in log final, core_words) Core case "songs without a song folder" in tests/core_standalone/budget_limits_check.cpp: the refusal words for requests, tokens, cost and an unknown price say "your songs without a song folder"; codes and numbers equal those of a song
- [x] T004 (reader; log final core_words, log green mg_4650 core_*) Add `SongSpan::songsWithoutFolder` (default false, words only) in include/midigenesis/workspace/provider_budget.h and its words in src/workspace/provider_budget.cpp (admitSpan, admitSong)
- [ ] T005 (reopened 2026-12-31: ruling 596 changes when the sign is written, not built yet; before that:) (reader; log final) Create src/gui/compose_record.h and src/gui/compose_record.cpp with `look()` and `ready()` per the state table in data-model.md (sign read before the store; the closed list for damaged; an older schema is usable; no comparison of error words); add both to src/gui/CMakeLists.txt
- [ ] T006 (reopened 2026-12-31: ruling 596 changes when the sign is written, not built yet; before that:) (reader: behaviour in log final; its text corrected in dadadadc51) Add `port()` to src/gui/compose_record.cpp: a port of its own over the ledger of this record (contracts/compose-record.md), order lock, store, period, sign, row; the store is begun under the record lock (`ProjectLock` on compose-calls) after a second look; own lock `ProjectLock` in compose-calls/running/<12 hex>, tried for at most 5 seconds and owned by the window's `ComposeRecord` and every port together; a lock folder that can't be written is "not writable" and not "busy"; a store that is gone after the first row is an error; `lastRefusal()`, also after a failed entry of an answer

## Phase 3: User Story 1 - The person learns that a request may have been billed (P1)

**Goal**: entered before the send; named once at the next start.

**Independent test**: `killedStudioNamesTheRequest`.

- [x] T007 [US1] (reader; red in log redC, green in log final) Tests in tests/gui/test_mg5309_compose_record.cpp: enteredBeforeTheSend, repairIsItsOwnRow, useNotEnteredNoRepair (row 25), finishedIsNotNamed, neverSentIsNotNamed, noTextInTheRecord (marker word in request and answer, every file under compose-calls and the sign)
- [x] T008 [US1] (reader; red in log redC, green in log final) Tests in tests/gui/test_mg5309_compose_record.cpp: killedStudioNamesTheRequest (child process ended while the stand-in holds the answer), cutOffRequestCountsFully, namedOnce, namedAgainWhenNotClosed, tenLinesThenANumber, startsSendNothing, unattendedStartKeepsTheNotice (no box, no told mark, nothing written by the smoke test)
- [x] T009 [US1] (reader; log final) Bind the port in `MainWindow::enterInSongRecord` (src/gui/mainwindow.cpp) for role `generate_compose`, the way Claude and a song that isn't attached; every other role and way unchanged
- [x] T010 [US1] (reader; log final) Add `unfinished()` and `told()` to src/gui/compose_record.cpp: take the lock of a period with open rows (an error while taking it counts as not free), settle rows never marked as not sent, `recoverInterrupted(label)` for the rest, list uncertain rows with code `budget.interrupted` and no `compose.interrupted_told` event, remove the lock folder of an ended window after its rows were changed
- [x] T011 [US1] (reader; log final) Show the notice at the start in `MainWindow::launch` (src/gui/mainwindow.cpp, src/gui/mainwindow.h) after showNewSongAnswersNotKept: one box, oldest first, at most 10 lines, then the number of the others; `told()` after it is closed

## Phase 4: User Story 2 - The limits hold across restarts (P1)

**Goal**: requests, tokens and cost count in every window and after a restart.

**Independent test**: `usedLimitHoldsAfterRestart`.

- [x] T012 [US2] (reader; red in log redC, green in log final) Tests in tests/gui/test_mg5309_compose_record.cpp: usedLimitHoldsAfterRestart (data rows requests, tokens, cost; the refusal names the limit, the use, the time and "your songs without a song folder"), songFolderCountsAlone, folderLaterCopiesNothing, scopeTextNamesTheSharedCount
- [x] T013 [US2] (reader; log final) Give the port the span of `songSpanFor` with songsWithoutFolder and the `countFrom` of MG-4650 in src/gui/mainwindow.cpp
- [x] T014 [US2] (reader; log final) Name the shared count in `limitScopeText` (src/qt/provider_parameters.cpp)

## Phase 5: User Story 3 - Without a record nothing is sent, and there is a way on (P1)

**Goal**: no guess about an unusable record; no dead end.

**Independent test**: `newCountReplacesADamagedRecord`.

- [x] T015 [US3] (reader; red in log redC, green in log final) Tests in tests/gui/test_mg5309_compose_record.cpp: unwritableRecordSendsNothing, busyRecordSendsNothing, missingRecordSendsNothing, goneWhileOpenSendsNothing, damagedRecordSendsNothing, emptiedRecordSendsNothing, newerRecordSendsNothing, startNamesTheUnusableRecord, firstRequestEverGoes, localModelGoesOn, olderRecordGoesOn, emptyFileWithoutTheSignIsTheFirstTime, unreadableForAMomentIsKept, newCountReplacesADamagedRecord, newCountRefusedChangesNothing, newCountLeavesANewerRecord, newCountLeavesABusyRecord, newCountFailuresAreSaid, questionNamesTheCutOffRequest, questionSaysWhatItCannotRead
- [x] T016 [US3] (reader; log final) Ask `ready()` in `composeWithProvider` (src/gui/mainwindow.cpp) directly after the check of the kept plans' folder and before the consent question; show the refusal and end
- [x] T017 [US3] (reader; log final) Say `lastRefusal()` in `noteBudgetStop` (src/gui/mainwindow.cpp) for this record
- [ ] T018 [US3] (reopened 2026-12-31: ruling 596 changes when the sign is written, not built yet; before that:) (reader; log final) Add `openRequests()` and `startNewCount(replace)` to src/gui/compose_record.cpp: under the record lock look again, then rename `calls.sqlite` and its two side files to `calls.sqlite.damaged-<UTC time>` and begin a new store with period, sign and restart event; a record that is usable by then only gets the restart event; never for a newer version or a record that can't be used now; the three files are renamed as one step (when one fails, the ones before it get their names back), so a failed renaming changes nothing; a failed new store is said
- [x] T019 [US3] (reader; log final, after the test's repair 55802f67c3) Name an unusable record in the status bar at every start in `MainWindow::launch` (src/gui/mainwindow.cpp), each state with its own words (rows 13a to 13c)
- [x] T031 [US3] (reader; red in logs redA, redE and redF, green in log final) Tests in tests/gui/test_mg5309_compose_record.cpp: requestsReadInPartMakeNoRoom, songOpensWithADamagedList (requests, events), activityNamesTheUnreadablePeriod
- [x] T032 [US3] (reader; log final) src/workspace_qt/sqlite_store.cpp: a read of budgets or requests that stops early is an error (FR-020), events stay as they were; src/orchestration/ai_activity.cpp names the period that can't be read
- [x] T033 [US3] (reader: converge-5313-code.md, part "MG-5309"; log g15-a123) Tests asked for by the outside reader of the code: yesWaitsForAnotherReplacement (SC-008, two rows), the row "the list of periods" of requestsReadInPartMakeNoRoom (FR-020), and in newerRecordSendsNothing the song folder as the way on (SC-003). Run at d33d8d6270: 48 of 48 tests passed (log slot4-next/g15-a123-test.log). None of the three was run on an old commit: the first has none (the record, the lock and the look under it came with one commit, 2e13723aad), and the other two would have needed one more build.

## Phase 6: User Story 4 - Two studios at once don't disturb each other (P2)

**Goal**: a running request is neither named nor changed; the last free request goes once.

**Independent test**: `runningStudioIsLeftAlone`.

- [x] T020 [US4] (reader; red in log redC, green in log final) Tests in tests/gui/test_mg5309_compose_record.cpp: runningStudioIsLeftAlone (a child process holds a request while a window starts), answerAfterAWindowClosed, lastRequestGoesOnce (two windows, 20 tries), twoStudiosReplaceOnce (both see the damaged record; the first replaces it and sends; the second gets its Yes after that: the first one's request is still in the record, and one damaged file is there)
- [x] T021 [US4] (reader; log final) Close the gaps that T020 shows in src/gui/compose_record.cpp; when it is green at once, record the log and that nothing was needed

## Phase 7: User Story 5 - Start a new count works without a song folder (P2)

**Goal**: the way out that the refusal names works.

**Independent test**: `newCountWithoutAFolder`.

- [x] T022 [US5] (reader; red in log redC, green in log green) Tests: newCountWithoutAFolder (both pages' buttons), newCountOfASongFolderOnly in tests/gui/test_mg5309_compose_record.cpp; in tests/gui/test_mg4650_song_limits.cpp `newCountNoSong` gets the new text and the next request goes, and `newCountButton` and `paramsNewCount` get the new sentence beside the button; in tests/gui/test_safe_questions.cpp the new question gets its row and a slot that answers the real box with Enter, Escape, the close button, No and Yes, and the new notices get their rows
- [x] T023 [US5] (reader; log final) Extend `MainWindow::startNewSongCount` (src/gui/mainwindow.cpp): without a song folder `startNewCount(false)`, one question with the default No when the record is missing or damaged, with the requests of `openRequests()`; which case starts this window's count again is in the contract; after No nothing changes
- [x] T024 [P] [US5] (reader; red in log redC, green in log green) The sentence beside the button and its accessible name in src/gui/provider_studio.cpp and src/gui/provider_parameters_panel.cpp

## Phase 8: Polish

- [x] T025 [P] (reader, by reading; no log can show it) docs/guides/ai-composer.md: songs without a song folder share one count that goes on after a restart; a song folder has its own; the count starts at zero there; also the sentence about Start a new count (lines 528 to 531: "the open song", "other songs keep their count"), and what to do when the record stays unusable
- [x] T026 [P] (reader, by reading; no log can show it) docs/guides/privacy-security.md: `compose-calls` in both tables "Where copies are kept", with the damaged file and the safety copy of an update
- [x] T027 (reader, by reading; the words still wait for the owner's yes) All owner words of C:/GIT/MidiGenesis-tmp/closeout/words-5309.md on one commit of their own; the file names every place; no test expects a word that the file doesn't hold
- [ ] T028 Only after the owner's own yes: planted faults of the table in plan.md as patches outside the repository, each red in its own tree, with one log. Without it: list each red side that the test commits show, and each that is missing; say plainly that "red before the code" doesn't prove the second look, the record lock or the closed list
  Red sides that whole old commits show (2026-12-28; no fault was planted):
  - 351ebda2ab: `core_words` (`g15-redB`).
  - f4445fcc73: 42 of the 43 window tests that stood there, `newCountNoSong`, `newCountButton` and `paramsNewCount` of MG-4650, and `test_safe_questions` (`g15-redC`). Green there: `localModelGoesOn`, which guards against going too far.
  - e9fd26faa5: `damagedRecordSendsNothing`, row "a damaged later page of requests": the request left (`g15-redD`). That says nothing about FR-020: there was no
    record at all at that commit, so every row sent. Only `usage()` in `g15-redA` shows a list that is read in part.
  - c5c5c7e16b with the later test files of 5277f9393e: `requestsReadInPartMakeNoRoom`, but only at `usage()`; `reserve` and a new count refused there already. `activityNamesTheUnreadablePeriod` (`g15-redA`, again at 5277f9393e in `g15-redF`).
  - 2e13723aad with the test files of 5277f9393e: `songOpensWithADamagedList`, row "events": the song didn't open (`g15-redE`).
  Not shown by any red run: the second look, the record lock and the closed list; each window test was red only because there was no record at all.
  `yesWaitsForAnotherReplacement` can't be shown red on an old commit: the commit that brought the record brought the lock and the look under it too.
  Before that commit it could be red only because there is no record. That it would notice a missing lock or look is known by reading alone.
- [x] T029 (logs g15-p5313, g15-p5313b and g15-p5309c; only the generated list of T034 is red) Targeted tests of quickstart.md and `ctest --preset agent-ninja-product`; name the log here
  Runs of 2026-12-28 in w-4783, logs `slot4-next/g15-*-test.log`. At the merged head ba65ad1738 (`g15-green`): 114 of 116 passed; the two reds were in the tests:
  `startNamesTheUnusableRecord` compared the whole status line although the program adds its sentence behind the text that is there, and
  `folderLaterCopiesNothing` waited for the studio's own question about unsaved changes. Both tests were mended (55802f67c3), no code; then all 48 of MG-5309 passed (`g15-fix2`).
  Product run of 2026-12-29 at bc56393c7c, together with MG-5313 (`g15-p5313-test.log`): 5499 of 5506 without a failure, 10 of them skipped. Seven red:
  - `test_accessibility_gate_ext` and `backlog.r8_514.ac03`: the text under the limits has 599 characters since T024, more than a spoken name may have (512). Mended: a short
    spoken name, the whole text as the description; no visible word changed. Green in `g15-p5313b-test.log` at 9b9ed15462.
  - `test_role_tool_option` and its `backlog.cap_0217` copy: MG-5313, see there. Green in the same log.
  - `governance.architecture` and `governance.architecture_indirect`: `src/gui/compose_record.cpp` opens its store and takes its lock itself
    (rule workspace-open-hosts-only, ADR 0008) and wasn't on the rule's list. Ruling 520: it joins the list (59a3c4e531), and neither function takes a path any more (529ce8e7f6).
    Green with all 48 tests of MG-5309 at b59e45f66d, 72 of 72 (`g15-p5309c-test.log`). The whole product run wasn't repeated after these mends; the gate does it.
  - `ux.inventory_drift`: a generated list (T034).
  22 tests were left out, because only the gate runs them (NOT-OUTSIDE-THE-GATE.txt): backlog.cap_0014.ac01_keyring_unavailable_no_canary, .ac02_wrong_value_zero_calls and .ac03_statuses_apart, backlog.mg_4535.ac02,
  test_ai_account, test_credentials, test_credentials_multikey, test_local_compatible, test_provider_smoke, test_provider_panel, test_real_validation_connect, studio.startup, studio.startup_classic,
  studio.startup_unknown_shell, studio.startup_workspace, studio.startup_own_profile, release.offline_pre_acceptance, governance.r6_multikey_redaction, cli.r6_studio_keys, cli.r6_studio_keys_redaction,
  cli.r6_studio_keys_import, qt.r7_credential_store.
- [x] T030 (reader: converge-5309-code.md and converge-5313-code.md, part "MG-5309"; logs g15-final and g15-a123) Converge by an outside reader
- [ ] T034 The generated lists in a separate last commit (was the second half of T030; the lead renews them once, on gate 15's candidate)

## Dependencies

- T001, T002 before everything. T004 to T006 before every story. T003 before T004.
- US1 (T007 to T011) before US2 to US5: they need the bound port of T009.
- US2, US3 and US5 change src/gui/mainwindow.cpp and are done one after the other. T018 before T023. T020's twoStudiosReplaceOnce needs T023 for its green side.
- T027 after all words are built. T028 to T030 last.

## Parallel examples

- T024, T025 and T026 touch different files.
- Inside a story the test task comes first; stories aren't built at the same time, because they share two files.

## Implementation strategy

The smallest useful part is US1 with US3: entered before the send, named after a crash, nothing sent without a record. US2 follows from the same port. The
feature joins only as a whole, because the refusal of US3 names the way out of US5.
