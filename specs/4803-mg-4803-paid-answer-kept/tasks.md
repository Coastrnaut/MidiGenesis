# Tasks: A paid answer counts as kept only once it was kept (Claude API verbs)

**Input**: Design documents from `specs/4803-mg-4803-paid-answer-kept/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/answer-line-and-notice.md

**Tests**: asked for. Each test task names the plant (a patch file outside the repository) that must turn it red.

## Phase 1: Setup

- [ ] T001 Work on MG-4716 with MG-4776 merged in (first base 3f3c5a8f05) and note the meeting points in specs/4803-mg-4803-paid-answer-kept/research.md

## Phase 2: Foundational

- [ ] T002 Write the closing line's `answer` = `arrived` | `none` in src/ai/api_verb_route.cpp; a song without a folder carries ruling 450's `no_stored_song` (join for gate 13) (FR-001, FR-013)
- [ ] T003 Add `recordAnswer` (one durable line: schema, event `answer`, call, id, way, at; refuses an unknown way or a malformed id) in src/ai/api_verb_route.cpp and include/midigenesis/ai/api_verb_route.h (FR-002, FR-008)
- [ ] T004 Read `answersNotKept` in `openCallsOf`, and `newSongAnswersNotKept` over all projects, in src/ai/api_verb_route.cpp (FR-005, FR-009, FR-013)

## Phase 3: User Story 1 - A lost paid answer is named (P1)

**Goal**: the next opening names it once. **Independent test**: arrive, stop, open.

- [ ] T005 [US1] Core cases `answers` in tests/ai/budget/api_verb_route_check.cpp: arrived without a line is read with its fields; none, an earlier version's line and another song are not; the resend stays refused; no text in the record (plant 1: the reader ignores `answer`; plant 2: the closing line says nothing)
- [ ] T006 [US1] Window case `lostAnswerNamedOnce` in tests/gui/test_mg4803_paid_answer_kept.cpp: Ask through the panel, the window lost without closing the question, the song opened again: title, line, 0 sends; OK; opened again: nothing; a window without questions gives the status line and marks nothing (plants 1 and 3: no `told` line)
- [ ] T007 [US1] The notice's group, title and "and N more answers" in `reopenNoticeText`, src/ai/api_verb_route.cpp (FR-005)
- [ ] T008 [US1] Status line, notice and `told` lines in `MainWindow::showOpenApiCalls`, src/gui/mainwindow.cpp (FR-006)
- [ ] T009 [US1] Window case `lostNewSongNamedInItsWindow` in tests/gui/test_mg4803_paid_answer_kept.cpp: Create in the New song with AI window, stop at the preview, next New song window names it once; the song windows do not (plant 4: no `unsaved_song`); and `lostNewSongNamedAtStart`: the real start of the studio names it once, with where to look, and says when a record can't be read (plant 9: the start says nothing; plant 10: such records aren't counted, also red in the core case)
- [ ] T010 [US1] `MainWindow::showNewSongAnswersNotKept` in src/gui/mainwindow.cpp, called by src/gui/studio_shell.cpp when it makes the window, and by the studio's start in `MainWindow::launch` (FR-013, FR-014)

## Phase 4: User Story 2 - A kept answer is never named (P1)

**Goal**: no false alarm. **Independent test**: each way to keep an answer, then open.

- [ ] T011 [US2] Window cases `keptAnswersNotNamed` in tests/gui/test_mg4803_paid_answer_kept.cpp: edit kept as a candidate, Create applied, saved as a file, discarded, deleted; each gives one line with its way and nothing is named (plant 5: the box tells nobody)
- [ ] T012 [US2] `AiAnswerBox` tells its owner once (signal `kept(callId, way)`) in src/gui/ai_answer_box.h and src/gui/ai_answer_box.cpp (FR-002, FR-003)
- [ ] T013 [US2] `VerbTransport::answerKept` in src/gui/ai_verb_transport.h (the song's mark is ruling 450's `setSongStored`, join for gate 13); the API transport remembers each call's song and writes the line, src/gui/api_verb_transport.h and src/gui/api_verb_transport.cpp (FR-004)
- [ ] T014 [US2] The panel passes the signal to the transport that sent the answer, and says when the song is in memory, src/gui/ai_verb_panel.h and src/gui/ai_verb_panel.cpp
- [ ] T015 [US2] The same for the boxes of the brief part, src/gui/brief_editor.h and src/gui/brief_editor.cpp

## Phase 5: User Story 3 - The record stays truthful when something fails (P2)

**Goal**: never a wrong "kept". **Independent test**: make each step fail, read the record.

- [ ] T016 [US3] Cases `failedKeepIsNoLine` in tests/gui/test_mg4803_paid_answer_kept.cpp: a file that can't be written, a song in memory that is applied but not stored, another transport chosen while the answer waits (plant 6: `in_song` also in memory; plant 7: the line goes to the current transport's song)
- [ ] T017 [US3] Window case `briefAnswersCountToo` in tests/gui/test_mg4803_paid_answer_kept.cpp (plant 8: the brief part's boxes tell nobody), and the core case in tests/ai/budget/api_verb_route_check.cpp: an answer line that can't be written returns an error and the call is still read as not kept (plant 1)

## Phase 6: Polish

- [ ] T018 Register the cases as `backlog.mg_4803.*` in tests/qt/CMakeLists.txt and tests/core/CMakeLists.txt
- [ ] T019 Build, run the feature's tests, then the route, panel, new-song and notice area tests; each plant red, then green
- [ ] T020 Say in docs/guides (the AI verbs page) what the notice about a lost answer means
- [ ] T021 List the new wording for the owner in specs/4803-mg-4803-paid-answer-kept/contracts/answer-line-and-notice.md

## Dependencies

- Phase 2 before all stories. US1 and US2 can be built side by side after it; US3 needs US2.
- Within a story the test is written before the code it checks. T018 to T021 last.

## Parallel examples

- US1: T007 (core) beside T008 (window). US2: T012 beside T013. All other tasks share files.

## Implementation strategy

US1 with Phase 2 alone would name every answer, kept or not; the smallest useful step is US1 and US2 together.

## Phase 7: Convergence

- [ ] T022 [US2] Write `in_song` for the brief and the first song of a Write before the repair question, one line per answer, in src/gui/brief_editor.cpp and src/gui/api_verb_transport.cpp; case `firstAnswerRecordedBeforeTheRepairQuestion` (plants 11 and 14) per FR-002 (partial)
- [ ] T023 [US1] Say that no record shows the answer was kept, and where to look first, instead of calling it lost, in src/ai/api_verb_route.cpp and src/gui/mainwindow.cpp; cases `answers_notice` and `lostAnswerNamedOnce` (plant 17) per FR-005 (contradicts)
- [ ] T024 [US1] Name the answers in the title when no open request is listed, also beside a damaged or newer line, and put the count of further open requests directly after them, in src/ai/api_verb_route.cpp; case `answers_notice` (plants 12 and 13) per FR-005 (partial)
- [ ] T025 [US1] Test an answer to a question, a real kill of the program after the answer, and the real notice box: `lostAnswerNamedOnce` and `killedAfterTheAnswer` in tests/gui/test_mg4803_paid_answer_kept.cpp per SC-001 (missing)
- [ ] T026 [US3] Test a candidate that can't be stored, text of a stopped request, a panel that closes or goes away during a request, and the New song window with a folder that is stored or not: `failedKeepIsNoLine`, `closedDuringTheRequest` and `newSongWindowStoresOrNot` in tests/gui/test_mg4803_paid_answer_kept.cpp (plants 15 and 16) per US3/AC1 (missing)
- [ ] T027 [US2] Test that an answer with transcripts on is still named, in tests/gui/test_mg4803_paid_answer_kept.cpp per US2/AC5 (missing)
- [ ] T028 [US3] Write `dropped` only when the answer is gone: the window closed, or another answer in its place, in src/gui/ai_answer_box.cpp, src/gui/ai_verb_panel.cpp, src/gui/ai_new_song_window.cpp and src/gui/mainwindow.cpp; case `discardedOnlyWhenTheStudioCloses` in tests/gui/test_mg4803_paid_answer_kept.cpp (plant 18) per FR-002 (partial)

## Phase 8: Convergence

- [ ] T029 [US1] Join for gate 13: a request of the New song with AI window without a closing line is named by ruling 450 at every opening of any song, and the start and that window don't name it again nor mark it as told, in src/ai/api_verb_route.cpp (`newSongAnswersNotKept`) and src/gui/mainwindow.cpp; cases `unclosedNewSongNotNamedAtStart` (a real kill after the send) in tests/gui/test_mg4803_paid_answer_kept.cpp and `answers_without_closing_line` in tests/ai/budget/api_verb_route_check.cpp per FR-013
- [ ] T030 [US1] Name a booked answer without a closing line, whose text MG-5231 could not store, as an answer not kept; the call stays listed until its closing line (join for gate 13), in src/ai/api_verb_route.cpp; case `answers_without_closing_line` (plants 20 and 23) per FR-005, FR-011, FR-015
- [ ] T031 [US3] Refuse an answer line and a closing line when the record is gone or holds no opening line of the call, inside the record's lock, in src/ai/api_verb_route.cpp; case `answers_without_closing_line` (plants 21 and 22) per FR-010 (contradicts)
- [ ] T032 [US3] Count a gone record with requests in its budget journal, and a record without a call's opening line, as not readable in full, in src/ai/api_verb_route.cpp; case `answers_without_closing_line` (plant 25) per FR-014 (missing)
- [ ] T033 [US1] Use MG-4716's title whenever an open request is listed, keep MG-4716's "and N older ones" before the answers (this replaces the wording of T024), and mark only the listed answers as told, in src/ai/api_verb_route.cpp and src/gui/mainwindow.cpp; case `answers_notice` (plants 12 and 13) per FR-005, FR-006 (contradicts)

## Phase 9: Convergence

- [ ] T034 [US3] Refuse a resend of a call whose own reservation is booked in its cost record, also without a closing line, in src/ai/api_verb_route.cpp (`resendRefusal`: reader 5's cost-record check, which the join for gate 13 keeps in place of this feature's own); the last part of case `keyed_resend` in tests/ai/budget/api_verb_route_check.cpp (plant 26) per FR-007
- [ ] T035 [US1] Set back at the start of each Write whether its song and its brief are on the draft line, in src/orchestration/sentence_song.cpp (`sendWrite`); the reply without a chart in tests/core/test_proof_e_flow.cpp (plant 27) per FR-002 (partial)

## Phase 10: Join for gate 13 (MG-5231, ruling 450, MG-5277)

- [ ] T036 [US1] An answer whose text MG-5231 stored is not named as not kept, for a song with or without a folder, in src/ai/api_verb_route.cpp (`AnswerLines`, `openCallsInKey`); the stored cases in `answers` and the damaged-record case in tests/ai/budget/api_verb_route_check.cpp, and test_api_verb_route's booked head in tests/gui/test_api_verb_route.cpp per FR-015
- [ ] T037 [US4] Give back once, under the cost limit lock, a reservation of the route whose call has no opening line, and name it at the opening, in src/ai/api_verb_route.cpp and src/gui/mainwindow.cpp per FR-016 (MG-5277)
- [ ] T038 [US4] Case `reserve_without_record` in tests/ai/budget/api_verb_route_check.cpp: a planted stop after `afterReservationForTest` gives back 1 line, a second opening 0; an opening line there, damaged or unreadable keeps it; another window holding the lock keeps it; plant: the opening line present and still given back turns it red, per SC-005 and US4
- [ ] T039 [US4] List the words that name an amount given back for the owner in specs/4803-mg-4803-paid-answer-kept/contracts/answer-line-and-notice.md and C:/GIT/MidiGenesis-tmp/closeout/words-4803-4666-g13.md
