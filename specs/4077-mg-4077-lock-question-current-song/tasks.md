# Tasks: "Change anyway" over a lock acts on the song as it is now, and says the truth about what was stored

**Input**: Design documents from `specs/4077-mg-4077-lock-question-current-song/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/answers.md, quickstart.md

**Tests**: asked for by the acceptance criteria (one planted fault each)

## Phase 1: Setup

- [X] T001 Read `src/gui/document.cpp` (apply, commitEdit), `src/orchestration/lock_check.cpp` (tempoKeyLockWarning) and `src/gui/mainwindow.cpp`
  (end of a composition job, the question)

## Phase 2: Foundational

None: MG-3931 and MG-3934 are on the branch.

## Phase 3: User Story 1 - The song changed behind the question (P1)

**Goal**: the newer song stays. **Independent test**: another song is loaded while the question is open.

- [X] T002 [US1] `tests/gui/test_tempo_key_lock_warning.cpp`, `songChangesBehindTheQuestion`: classic song and song folder; another song during the
  question with both answers, the same song again, an earlier edit stored meanwhile, another writer in the folder (`tests/gui/test_refused_edit_told.cpp`, `anotherWriterBehindTheQuestion`)
- [X] T003 [US1] `src/gui/document.cpp`, `apply`: compare the song asked about with the song shown after the answer; refusal
  `doc.lock_warning.song_changed` with the words of contracts/answers.md

## Phase 4: User Story 2 - In a song folder the answer is the truth (P1)

**Goal**: reported as done is stored. **Independent test**: key change between two note edits in the main window.

- [X] T004 [US2] `tests/gui/test_refused_edit_told.cpp`, `changedKeyOverLocks`: locked section and locked track, both answers, real delay, the window's
  own question, the folder opened again

## Phase 5: User Story 3 - No needless question (P2)

**Goal**: the question is about tempo, metre and key only. **Independent test**: a note edit with unreadable region locks.

- [X] T005 [P] [US3] `tests/core_standalone/tempo_key_lock_warning_check.cpp`: unreadable locks with a note edit, a tempo, a metre and a key change
- [X] T006 [US3] `src/orchestration/lock_check.cpp`, `tempoKeyLockWarning`: the mark for unreadable locks only when one of the three differs

## Phase 6: Polish

- [X] T007 Build and run the tests of quickstart.md
- [X] T008 Plant the four faults of quickstart.md one by one, note which test fails, take each back; write `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-4077-results.md` (result: 3 of 3 tests of quickstart.md passed, planted faults caught: 4077a by songChangesBehindTheQuestion, anotherWriterBehindTheQuestion; 3931a by refusedWithoutAQuestion, everyWayAgainstEveryLock, undoInPassage and more; 4077c by tempo_key_lock_warning_check.cpp; 3934d by changedKeyOverLocks, anotherWriterBehindTheQuestion; the full record moved out of the repository to C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-4077-results.md)

## Dependencies

T001 first. T002 before T003, T005 before T006. The stories do not depend on each other. T007 and T008 last.

**Parallel**: T005 beside T002 (other file).

## Implementation Strategy

Story 1 is the smallest useful part. Story 2 is the proof of MG-3931 and MG-3934 in the window, story 3 a small correction.
