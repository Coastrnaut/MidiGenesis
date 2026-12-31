# Tasks: The recovery file of an unsaved song stays readable

**Input**: Design documents from `specs/4496-mg-4496-recovery-file-stays-readable/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md

**Tests**: asked for (tests come first). Each names the planted fault that must turn it red.

## Phase 1: Setup

No task: existing files only.

## Phase 2: User Story 1 - The newest song comes back, however long I worked (P1)

**Goal**: a large file is read and cut down. **Independent test**: test_project.

- [x] T001 (red on the older code 8938277905, `io.too_large`: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4496/red-8938277905-test.log; passed: green2-cases.log line 109 there, and `test_project` in gate 15, run MG-1807 20261229T104250Z at c6a238703a) [US1] Test largeJournalGivesItsNewestSong in tests/unit/test_project.cpp: 257 MiB, the newest song, then the next save cuts the file [planted: no reading from the end] (FR-001, SC-001)
- [ ] T002 [US1] Test trimmedJournalKeepsTwoSongs in tests/unit/test_project.cpp: two songs stay, no file left beside it, a torn end gives the earlier song, a file held open by another program (on Windows also: the file was added to, not cut), a file without a whole song [planted: only
  the new song stays; a file without a whole song is replaced; cut by truncating in place] (FR-002, FR-003, FR-004, SC-002)
- [x] T003 [US1] Reading from the end and the project limits in src/core/project.cpp (FR-001, FR-008)
- [x] T004 [US1] The cut and the refusal of a song that is too large in src/core/project.cpp and include/midigenesis/core/project.h (FR-002, FR-003, FR-004, FR-007)
- [x] T005 [P] [US1] The check sum of a large file at import in src/workspace/legacy_import.cpp (Edge Cases)
- [ ] T012 [US1] Test tooLargeSongIsRefused in tests/unit/test_project.cpp: with a small reading limit (the journal's read limits; those of a project file in the product) a record above it is refused with `journal.too_large` and the file stays byte for byte as it was [planted: no refusal] (FR-007)
- [x] T013 [US1] The read limits as a value of the journal, used for reading from the end, for the parse and for the refusal, in include/midigenesis/core/project.h and src/core/project.cpp (FR-007)
- [ ] T016 [US1] Test tooManyElementsIsRefusedBeforeTheCut in tests/unit/test_project.cpp: a file large enough to be cut, a song past a small element limit: refused with `journal.too_large`, not cut, the earlier song still read (ruling 510, R2) [red on the code before T017: the song is written] (FR-007)
- [x] T017 [US1] The parse with the read limits before writing, when the size could pass the element limit, in src/core/project.cpp (FR-007)
- [ ] T018 [US1] Test heldLargeJournalIsWaitedFor in tests/unit/test_project.cpp: a 257 MiB file held for 300 ms gives its newest song (ruling 510, R3) [red on Windows with a plain open] (FR-009)
- [x] T019 [US1] The end of the file opened after waiting for a held file in src/core/project.cpp (FR-009)

## Phase 3: User Story 2 - An unchanged song isn't written again (P2)

**Goal**: no growth without a change. **Independent test**: test_project.

- [ ] T006 [US2] Test unchangedSongIsNotWrittenAgain in tests/unit/test_project.cpp: same song, another song in between, torn end [planted: always write] (FR-005, SC-003)
- [x] T007 [US2] The comparison with the end of the file in src/core/project.cpp (FR-005)

## Phase 4: User Story 3 - An unreadable recovery file is named and kept (P2)

**Goal**: the person knows, the file stays, and a later crash is still offered. **Independent test**: test_recovery_journal_kept.

- [ ] T008 [US3] Test unreadableJournalIsSaidAndMovedAside in tests/gui/test_recovery_journal_kept.cpp: the file is moved aside byte for byte and named, the window goes on with recovery.mgj, the moved file unchanged after a close [planted: the message without keeping the file] (FR-006, SC-004)
- [x] T009 [US3] lookAtRecovery (it replaced unreadableRecovery) in src/gui/document.h and src/gui/document.cpp, the line in src/gui/mainwindow.cpp (FR-006)
- [ ] T014 [US3] Test laterCrashOfferedAfterAnUnreadableFile in tests/gui/test_recovery_journal_kept.cpp: unreadable file, start, new work, crash, the next start offers the work (ruling 510, R1) [red on the code before T015: the work is in recovery-2.mgj and nothing is offered] (FR-006, SC-005)
- [x] T015 [US3] setAsideUnreadableJournal in src/gui/document.h and src/gui/document.cpp, the move and its words in src/gui/mainwindow.cpp; "keep for later" only when the move fails (FR-006)

- [ ] T020 [US3] Tests heldGoodSongIsKeptAndOfferedLater (held 350 ms and 1.2 s under the window's 0.25 s: not moved, said, bytes unchanged, offered at the next start) and damagedHeldFileCantBeMoved (the failed move, row 1b, the autosave goes to recovery-2.mgj, the file unchanged) in tests/gui/test_recovery_journal_kept.cpp [red on the code before T021] (FR-006, second reading F1)
- [x] T021 [US3] One read at the start (lookAtRecovery), no move on io.* or a newer version, platform::renameFileNoReplace in include/midigenesis/core/platform.h and src/platform/platform.cpp, N1 in src/gui/document.cpp and src/gui/mainwindow.cpp (FR-006)
- [ ] T022 [US3] Test besideFileOfferedAtALaterStart: a newer version's file stays and is named; recovery-2.mgj is not offered while a running window uses it, and is offered after both windows stop [red on the code before T023] (FR-010, ruling 511, N3)
- [x] T023 [US3] besideJournals, the claim of a journal path (this process and a named lock), the newest song offered and the others named, keepJournalForLater with the stem of recovery-<n>.mgj, in src/gui/document.h, src/gui/document.cpp and src/gui/mainwindow.cpp (FR-010)
- [x] T024 [US3] T1 (third reading): in heldGoodSongIsKeptAndOfferedLater and damagedHeldFileCantBeMoved the window is made before the HeldFile, so that the hold outlasts the wait, in tests/gui/test_recovery_journal_kept.cpp (FR-006)
- [x] T025 [US3] Tests journalMarkFollowsTheNamedLock (another thread holds the named locks of recovery-2.mgj and recovery-3.mgj: its song isn't offered, useJournal is refused and the path stays, keepJournalForLater takes recovery-4.mgj; once free, the song is offered) and twoSongFilesWrittenLastOffered (US3 scenario 6, file times set by hand) in tests/gui/test_recovery_journal_kept.cpp [before T026 they don't compile, since useJournal returned nothing; not a failed check] (FR-010, third reading B1)
- [x] T026 [US3] B1: setJournalPath and useJournal say whether the mark was got; checkRecovery offers the newest song whose file this window gets and goes on at the usual path when none is left; keepJournalForLater takes the next number; journalLockNameFor for the tests, in src/gui/document.h, src/gui/document.cpp and src/gui/mainwindow.cpp (FR-010)
- [x] T027 [US3] Tests (fourth reading): T2 journalTakenBetweenLookAndTake, through the test seam setBeforeMarkForTest (another start takes recovery-3.mgj between looking and taking: left out, unnamed, recovery-2.mgj offered; recovery-4.mgj gone in that gap: left out; a name taken in that gap: keepJournalForLater takes the next number); T3 twoSongFilesWrittenLastOffered with the later file at the lower number; the helper thread released also when a check fails, in tests/gui/test_recovery_journal_kept.cpp (FR-010)
- [x] T028 [US3] B3 (fourth reading): once the mark is got, the file must still be there with the time it had when it was read, else it is left out and the window goes back to its path, in src/gui/mainwindow.cpp; the seam setBeforeMarkForTest in src/gui/document.h and src/gui/document.cpp (FR-010)

## Phase 5: Polish

- [x] T010 [P] Both places in docs/guides/troubleshooting.md
- [ ] T029 [P] W1 (fourth reading): the recovery files' row in both tables of docs/guides/privacy-security.md ("Where copies are kept" and "Where it is kept"), for the owner's yes
- [x] T011 The older tests of the recovery file in tests/unit/test_project.cpp and tests/gui/test_recovery_journal_kept.cpp stay green unchanged (FR-008)

## Dependencies

T003 before T004; T013 before T017. The stories don't depend on each other.

## Implementation Strategy

Story 1 first; stories 2 and 3 in any order.
