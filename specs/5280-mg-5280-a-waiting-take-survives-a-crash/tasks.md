# Tasks: A recording that waits survives a crash (MG-5280)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/words.md](contracts/words.md)

**Tests**: written first and shown red on the unchanged program. A planted fault runs only after the owner's yes. The boxes are ticked from outside.

## Phase 1: Setup

- [ ] T001 The owner answers D1, D2 and D3 and the privacy row (contracts/words.md), and MG-4496 is on this branch; answers into specs/5280-mg-5280-a-waiting-take-survives-a-crash/spec.md. Nothing below starts before it
- [ ] T002 Look up which tests check that nothing is stored (MG-522, MG-4461) and list them, whether something copies the whole data folder, and whether a studio without this feature restores a recovery record with a mark (plan, step 9), in specs/5280-mg-5280-a-waiting-take-survives-a-crash/research.md

## Phase 2: Foundational

- [ ] T003 Core check in tests/core_standalone/mg5280_waiting_take_check.cpp: written and read back note for note, damaged, newer schema, over 100,000 notes, no safety copy, only the fields of FR-003, the local data folder and not the roaming one (FR-002), folder for the owner only (FR-013), the three states, a held file, an unfinished file removed, whose file it is (another process, a second window of the same process, two starts, no lock), 10,000 notes in less than 0.2 s
- [ ] T004 include/midigenesis/workspace/waiting_take.h and src/workspace/waiting_take.cpp as in data-model.md, and the shared helper that says whose file it is
- [ ] T023 The song's number, place, title and the random mark in the recovery file, and the track's check number, noted at the start and at each change of the same song, in src/gui/midi_recorder.cpp and src/gui/document.cpp (before T006)

## Phase 3: User Story 1 - It comes back after a crash (P1)

**Independent Test**: end the program by force while the review is open; open the song.

- [ ] T005 [US1] tests/gui/test_waiting_take.cpp: storedBeforeTheReviewIsShown, endedByForceComesBack (20 times), comesBackOnEveryWay, cantBeStoredSaysSo, damagedIsNamedAndLeft, readOnlyWaits, restoredSongBringsIt (single file, never saved), questionsInOrder (FR-004), heldIsTriedAgain, windowWithoutQuestionsSaysSo; red
- [ ] T006 [US1] Store in `stop()` and take back in src/gui/midi_recorder.cpp
- [ ] T007 [US1] Offer after the kept edits, after a song file and after the recovery journal in src/gui/mainwindow.cpp; the line on top in src/gui/take_review_dialog.cpp

## Phase 4: User Story 2 - The end of the session (P1)

**Independent Test**: the session's end while a recording waits and while one runs.

- [ ] T008 [US2] tests/gui/test_waiting_take.cpp: sessionEndWhileWaiting, sessionEndWhileRecording, sessionEndStoppedAgain, reviewStaysShutAtSessionEnd, noQuestionAtSessionEnd (the window closes, the copy waits; not on macOS), within the time of FR-007; red
- [ ] T009 [US2] Stop a running recording first in `commitDataRequest`, and no question in `askAboutRecordedTake` while `sessionEnds_` holds, src/gui/mainwindow.cpp
- [ ] T010 [US2] On a Mac: sign out while a recording waits, by hand; the result goes into research.md

## Phase 5: User Story 3 - Nothing stays behind (P1)

**Independent Test**: Keep and save, Discard, on every way to decide.

- [ ] T011 [US3] tests/gui/test_waiting_take.cpp: discardLeavesNothing, keepLeavesNothingOnceSaved (folder, file, song given up, Undo and save), autosaveKeepsTheCopy, refusedKeepKeepsIt, folderGivesNotesBack, endedByForceAfterKeep, storedThenEndedAsksNothing, cantBeDeletedNow (each state); red where the program can show it
- [ ] T012 [US3] The states and the removal, src/gui/midi_recorder.cpp and src/gui/document.cpp

## Phase 6: User Story 4 - Never a wrong song (P1)

**Independent Test**: change the song from outside, copy its folder, open a second window.

- [ ] T013 [US4] tests/gui/test_waiting_take.cpp: anotherSongShowsNothing, copiedFolderShowsNothing, movedFolderShowsIt, changedTrackRefuses, usedArmedTrackIsStored, otherSongWhileRecording, waitingForAnotherSongFirst, otherWindowKeepsItsOwn (other studio, same studio), twoStartsOneOffer, severalOldestFirst, sameRecoveryNameOtherSong (a later session's `recovery.mgj` and `recovery-2.mgj`: not offered, listed), samePlaceOtherTitle (not offered, listed)
- [ ] T014 [US4] Comparing song and track, the words for a changed track, and the lock until the decision, src/gui/document.cpp and src/gui/midi_recorder.cpp

## Phase 7: User Story 5 - The list (P2, follows D2)

**Independent Test**: two recordings, one song deleted; both are in the list.

- [ ] T015 [US5] tests/gui/test_waiting_take.cpp: listNamesAll, runningWindowHasNoDelete, unreadableCanBeDeleted, deleteAsksFirst, unsavedSongIsAnnounced
- [ ] T016 [US5] src/gui/waiting_takes_dialog.h, src/gui/waiting_takes_dialog.cpp and the action in src/gui/mainwindow.cpp

## Phase 8: Polish

- [ ] T017 archivesStayTheSame in tests/gui/test_waiting_take.cpp (SC-005)
- [ ] T024 The words of the questions at closing and opening (FR-016), src/gui/mainwindow.cpp; slot storedIsntCalledLost
- [ ] T018 [P] docs/guides/professional.md and docs/guides/troubleshooting.md, with the sentence about a running recording (FR-017)
- [ ] T019 docs/guides/privacy-security.md, only after the owner's yes to the sentence in contracts/words.md
- [ ] T020 The new sentences of MG-522 FR-012, MG-4499 and MG-4461 (FR-015), where the lead wants it (an amendment, because that spec is passed)
- [ ] T021 The tests of MG-522, MG-4461, MG-5279 and MG-4499 unchanged (SC-006), and the full suites with a green log and its sha in the spec folder; on Windows by the lead
- [ ] T022 Planted faults of quickstart.md, only after the owner's yes

## Dependencies

T001 before all. T003, T004 and T023 before the stories. US1 before US2, US3 and US4; US5 last. Most tasks share test_waiting_take.cpp and midi_recorder.cpp, so they go one after the other; only T018 can run beside others.

## Order of delivery

US1 to US4 belong together: US1 alone would offer discarded recordings again. US5 can follow.
