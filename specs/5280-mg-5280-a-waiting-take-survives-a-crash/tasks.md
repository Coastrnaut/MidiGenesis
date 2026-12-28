# Tasks: A recording that waits survives a crash (MG-5280)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/words.md](contracts/words.md)

**Tests**: written first and shown red on the unchanged program. A planted fault runs only after the owner's yes. The boxes are ticked from outside.

## Phase 1: Setup

- [ ] T001 The lead or the owner answers D1, D2 and D3 in specs/5280-mg-5280-a-waiting-take-survives-a-crash/spec.md. Nothing below starts before it
- [ ] T002 Look up which tests check that nothing is stored (MG-522, MG-4461) and list them in specs/5280-mg-5280-a-waiting-take-survives-a-crash/research.md

## Phase 2: Foundational

- [ ] T003 Core check in tests/core_standalone/mg5280_waiting_take_check.cpp: written and read back note for note, damaged, newer schema, over 100,000 notes, no safety copy, only the fields of FR-003, folder for the owner only (FR-013), lock held by another process, 10,000 notes in less than 0.2 s
- [ ] T004 include/midigenesis/workspace/waiting_take.h and src/workspace/waiting_take.cpp as in data-model.md

## Phase 3: User Story 1 - It comes back after a crash (P1)

**Independent Test**: end the program by force while the review is open; open the song.

- [ ] T005 [US1] tests/gui/test_waiting_take.cpp: storedBeforeTheReviewIsShown, endedByForceComesBack (20 times), comesBackOnEveryWay, cantBeStoredSaysSo, damagedIsNamedAndLeft, readOnlyWaits, keptEditsAreAskedFirst (FR-004), windowWithoutQuestionsSaysSo; red
- [ ] T006 [US1] Store in `stop()` and take back in src/gui/midi_recorder.cpp
- [ ] T007 [US1] Offer after the kept edits, after a song file and after the recovery journal in src/gui/mainwindow.cpp; the line on top in src/gui/take_review_dialog.cpp

## Phase 4: User Story 2 - The end of the session (P1)

**Independent Test**: the session's end while a recording waits and while one runs.

- [ ] T008 [US2] tests/gui/test_waiting_take.cpp: sessionEndWhileWaiting, sessionEndWhileRecording, sessionEndStoppedAgain, within the time of FR-007; red
- [ ] T009 [US2] Stop a running recording first in `commitDataRequest`, src/gui/mainwindow.cpp
- [ ] T010 [US2] On a Mac: sign out while a recording waits, by hand; the result goes into research.md

## Phase 5: User Story 3 - Nothing stays behind (P1)

**Independent Test**: Keep and save, Discard, on every way to decide.

- [ ] T011 [US3] tests/gui/test_waiting_take.cpp: discardLeavesNothing, keepLeavesNothingOnceSaved (folder, file, autosave, song given up), refusedKeepKeepsIt, endedByForceAfterKeep, cantBeDeletedNow; red where the program can show it
- [ ] T012 [US3] Mark as decided and remove, src/gui/midi_recorder.cpp and src/gui/document.cpp

## Phase 6: User Story 4 - Never a wrong song (P1)

**Independent Test**: change the song from outside, copy its folder, open a second window.

- [ ] T013 [US4] tests/gui/test_waiting_take.cpp: anotherSongShowsNothing, copiedFolderShowsNothing, movedFolderShowsIt, changedTrackRefuses, usedArmedTrackIsStored, otherWindowKeepsItsOwn, severalOldestFirst
- [ ] T014 [US4] The song's place and number, the track's check number and the lock, src/gui/document.cpp and src/gui/midi_recorder.cpp

## Phase 7: User Story 5 - The list (P2, follows D2)

**Independent Test**: two recordings, one song deleted; both are in the list.

- [ ] T015 [US5] tests/gui/test_waiting_take.cpp: listNamesAll, deleteAsksFirst, unsavedSongIsAnnounced
- [ ] T016 [US5] src/gui/waiting_takes_dialog.h, src/gui/waiting_takes_dialog.cpp and the action in src/gui/mainwindow.cpp

## Phase 8: Polish

- [ ] T017 archivesStayTheSame in tests/gui/test_waiting_take.cpp (SC-005)
- [ ] T018 [P] docs/guides/professional.md and docs/guides/troubleshooting.md
- [ ] T019 docs/guides/privacy-security.md, only after the owner's yes to the sentence in contracts/words.md
- [ ] T020 The new sentence of MG-522 FR-012, where the lead wants it (an amendment, because that spec is passed)
- [ ] T021 The tests of MG-522, MG-4461, MG-5279 and MG-4499 unchanged (SC-006), and the full suites with a green log and its sha in the spec folder; on Windows by the lead
- [ ] T022 Planted faults of quickstart.md, only after the owner's yes

## Dependencies

T001 before all. T003 and T004 before the stories. US1 before US2, US3 and US4; US5 last. Most tasks share test_waiting_take.cpp and midi_recorder.cpp, so they go one after the other; only T018 can run beside others.

## Order of delivery

US1 to US4 belong together: US1 alone would offer discarded recordings again. US5 can follow.
