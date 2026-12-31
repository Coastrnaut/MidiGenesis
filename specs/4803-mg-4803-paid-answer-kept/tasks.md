# Tasks: A paid answer counts as kept only once it was kept (Claude API verbs)

**Input**: Design documents from `specs/4803-mg-4803-paid-answer-kept/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/answer-line-and-notice.md

**Tests**: asked for. Each test task names the plant (a patch file outside the repository) that must turn it red.

## Phase 1: Setup

- T001 ~~Work on MG-4716 with MG-4776 merged in (first base 3f3c5a8f05) and note the meeting points in specs/4803-mg-4803-paid-answer-kept/research.md~~ Struck 2026-12-28: a reading step, met in substance (research.md, "All points come from reading the code at 3f3c5a8f05", D1..D4), but no log proves a reading (`closeout/box-verdicts-g14.md`, fourth batch, outside reader).

## Phase 2: Foundational

- [x] T002 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET, code read; its cases Passed in gate 14, MG-1807 run 20261228T230637Z) Write the closing line's `answer` = `arrived` | `none` in src/ai/api_verb_route.cpp; a song without a folder carries ruling 450's `no_stored_song` (join for gate 13) (FR-001, FR-013)
- [x] T003 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET, code read; its cases Passed in gate 14, MG-1807 run 20261228T230637Z) Add `recordAnswer` (one durable line: schema, event `answer`, call, id, way, at; refuses an unknown way or a malformed id) in src/ai/api_verb_route.cpp and include/midigenesis/ai/api_verb_route.h (FR-002, FR-008)
- [x] T004 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET, code read; its cases Passed in gate 14, MG-1807 run 20261228T230637Z) Read `answersNotKept` in `openCallsOf`, and `newSongAnswersNotKept` over all projects, in src/ai/api_verb_route.cpp (FR-005, FR-009, FR-013)

## Phase 3: User Story 1 - A lost paid answer is named (P1)

**Goal**: the next opening names it once. **Independent test**: arrive, stop, open.

- [x] T005 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET, its cases Passed in gate 14, MG-1807 run 20261228T230637Z; the plants named here are T019's run) [US1] Core cases `answers` in tests/ai/budget/api_verb_route_check.cpp: arrived without a line is read with its fields; none, an earlier version's line and another song are not; the resend stays refused; no text in the record (plant 1: the reader ignores `answer`; plant 2: the closing line says nothing)
- [x] T006 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET, its cases Passed in gate 14, MG-1807 run 20261228T230637Z; the plants named here are T019's run) [US1] Window case `lostAnswerNamedOnce` in tests/gui/test_mg4803_paid_answer_kept.cpp: Ask through the panel, the window lost without closing the question, the song opened again: title, line, 0 sends; OK; opened again: nothing; a window without questions gives the status line and marks nothing (plants 1 and 3: no `told` line)
- [x] T007 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET, code read; its cases Passed in gate 14, MG-1807 run 20261228T230637Z) [US1] The notice's group, title and "and N more answers" in `reopenNoticeText`, src/ai/api_verb_route.cpp (FR-005)
- [x] T008 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET, code read; its cases Passed in gate 14, MG-1807 run 20261228T230637Z) [US1] Status line, notice and `told` lines in `MainWindow::showOpenApiCalls`, src/gui/mainwindow.cpp (FR-006)
- [x] T009 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET, its cases Passed in gate 14, MG-1807 run 20261228T230637Z; the plants named here are T019's run) [US1] Window case `lostNewSongNamedInItsWindow` in tests/gui/test_mg4803_paid_answer_kept.cpp: Create in the New song with AI window, stop at the preview, next New song window names it once; the song windows do not (plant 4: no `unsaved_song`); and `lostNewSongNamedAtStart`: the real start of the studio names it once, with where to look, and says when a record can't be read (plant 9: the start says nothing; plant 10: such records aren't counted, also red in the core case)
- [x] T010 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET, code read; its cases Passed in gate 14, MG-1807 run 20261228T230637Z) [US1] `MainWindow::showNewSongAnswersNotKept` in src/gui/mainwindow.cpp, called by src/gui/studio_shell.cpp when it makes the window, and by the studio's start in `MainWindow::launch` (FR-013, FR-014)

## Phase 4: User Story 2 - A kept answer is never named (P1)

**Goal**: no false alarm. **Independent test**: each way to keep an answer, then open.

- [x] T011 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET, its cases Passed in gate 14, MG-1807 run 20261228T230637Z; the plants named here are T019's run) [US2] Window cases `keptAnswersNotNamed` in tests/gui/test_mg4803_paid_answer_kept.cpp: edit kept as a candidate, Create applied, saved as a file, discarded, deleted; each gives one line with its way and nothing is named (plant 5: the box tells nobody)
- [x] T012 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET, code read; its cases Passed in gate 14, MG-1807 run 20261228T230637Z) [US2] `AiAnswerBox` tells its owner once (signal `kept(callId, way)`) in src/gui/ai_answer_box.h and src/gui/ai_answer_box.cpp (FR-002, FR-003)
- [x] T013 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET, code read; its cases Passed in gate 14, MG-1807 run 20261228T230637Z) [US2] `VerbTransport::answerKept` in src/gui/ai_verb_transport.h (the song's mark is ruling 450's `setSongStored`, join for gate 13); the API transport remembers each call's song and writes the line, src/gui/api_verb_transport.h and src/gui/api_verb_transport.cpp (FR-004)
- [x] T014 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET, code read; its cases Passed in gate 14, MG-1807 run 20261228T230637Z) [US2] The panel passes the signal to the transport that sent the answer, and says when the song is in memory, src/gui/ai_verb_panel.h and src/gui/ai_verb_panel.cpp
- [x] T015 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET, code read; its cases Passed in gate 14, MG-1807 run 20261228T230637Z) [US2] The same for the boxes of the brief part, src/gui/brief_editor.h and src/gui/brief_editor.cpp

## Phase 5: User Story 3 - The record stays truthful when something fails (P2)

**Goal**: never a wrong "kept". **Independent test**: make each step fail, read the record.

- [x] T016 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET, its cases Passed in gate 14, MG-1807 run 20261228T230637Z; the plants named here are T019's run) [US3] Cases `failedKeepIsNoLine` in tests/gui/test_mg4803_paid_answer_kept.cpp: a file that can't be written, a song in memory that is applied but not stored, another transport chosen while the answer waits (plant 6: `in_song` also in memory; plant 7: the line goes to the current transport's song)
- [x] T017 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET, its cases Passed in gate 14, MG-1807 run 20261228T230637Z; the plants named here are T019's run) [US3] Window case `briefAnswersCountToo` in tests/gui/test_mg4803_paid_answer_kept.cpp (plant 8: the brief part's boxes tell nobody), and the core case in tests/ai/budget/api_verb_route_check.cpp: an answer line that can't be written returns an error and the call is still read as not kept (plant 1)

## Phase 6: Polish

- [x] T018 (outside reader, `closeout/box-verdicts-g14.md` fourth batch: MET, backlog.mg_4803.* registered in tests/qt and tests/core and all Passed in gate 14, MG-1807 run 20261228T230637Z) Register the cases as `backlog.mg_4803.*` in tests/qt/CMakeLists.txt and tests/core/CMakeLists.txt
- [ ] T019 Build, run the feature's tests, then the route, panel, new-song and notice area tests; each plant red, then green
- [x] T020 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET by reading, docs/guides/ai-composer.md 237-239; the task asks for a text, not a run) Say in docs/guides (the AI verbs page) what the notice about a lost answer means
- [x] T021 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET by reading, the contract's lines 22-30 and table; the task asks for a text, not a run) List the new wording for the owner in specs/4803-mg-4803-paid-answer-kept/contracts/answer-line-and-notice.md

## Dependencies

- Phase 2 before all stories. US1 and US2 can be built side by side after it; US3 needs US2.
- Within a story the test is written before the code it checks. T018 to T021 last.

## Parallel examples

- US1: T007 (core) beside T008 (window). US2: T012 beside T013. All other tasks share files.

## Implementation strategy

US1 with Phase 2 alone would name every answer, kept or not; the smallest useful step is US1 and US2 together.

## Phase 7: Convergence

- [x] T022 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET by its cases, Passed in gate 14, MG-1807 run 20261228T230637Z; plants are T019's run) [US2] Write `in_song` for the brief and the first song of a Write before the repair question, one line per answer, in src/gui/brief_editor.cpp and src/gui/api_verb_transport.cpp; case `firstAnswerRecordedBeforeTheRepairQuestion` (plants 11 and 14) per FR-002 (partial)
- [x] T023 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET by its cases, Passed in gate 14, MG-1807 run 20261228T230637Z; plants are T019's run) [US1] Say that no record shows the answer was kept, and where to look first, instead of calling it lost, in src/ai/api_verb_route.cpp and src/gui/mainwindow.cpp; cases `answers_notice` and `lostAnswerNamedOnce` (plant 17) per FR-005 (contradicts)
- [x] T024 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET by its cases, Passed in gate 14, MG-1807 run 20261228T230637Z; plants are T019's run) [US1] Name the answers in the title when no open request is listed, also beside a damaged or newer line, and put the count of further open requests directly after them, in src/ai/api_verb_route.cpp; case `answers_notice` (plants 12 and 13) per FR-005 (partial)
- [x] T025 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET by its cases, lostAnswerNamedOnce and killedAfterTheAnswer Passed in gate 14, MG-1807 run 20261228T230637Z) [US1] Test an answer to a question, a real kill of the program after the answer, and the real notice box: `lostAnswerNamedOnce` and `killedAfterTheAnswer` in tests/gui/test_mg4803_paid_answer_kept.cpp per SC-001 (missing)
- [x] T026 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET by its cases, failedKeepIsNoLine, closedDuringTheRequest and newSongWindowStoresOrNot Passed in gate 14, MG-1807 run 20261228T230637Z; plants are T019's run) [US3] Test a candidate that can't be stored, text of a stopped request, a panel that closes or goes away during a request, and the New song window with a folder that is stored or not: `failedKeepIsNoLine`, `closedDuringTheRequest` and `newSongWindowStoresOrNot` in tests/gui/test_mg4803_paid_answer_kept.cpp (plants 15 and 16) per US3/AC1 (missing)
- [x] T027 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET by its case, transcriptsDoNotCountAsKept Passed in gate 14, MG-1807 run 20261228T230637Z) [US2] Test that an answer with transcripts on is still named, in tests/gui/test_mg4803_paid_answer_kept.cpp per US2/AC5 (missing)
- [x] T028 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET by its case, discardedOnlyWhenTheStudioCloses Passed in gate 14, MG-1807 run 20261228T230637Z; plants are T019's run) [US3] Write `dropped` only when the answer is gone: the window closed, or another answer in its place, in src/gui/ai_answer_box.cpp, src/gui/ai_verb_panel.cpp, src/gui/ai_new_song_window.cpp and src/gui/mainwindow.cpp; case `discardedOnlyWhenTheStudioCloses` in tests/gui/test_mg4803_paid_answer_kept.cpp (plant 18) per FR-002 (partial)

## Phase 8: Convergence

- [x] T029 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET by its cases, unclosedNewSongNotNamedAtStart Passed in gate 14, MG-1807 run 20261228T230637Z; plants are T019's run) [US1] Join for gate 13: a request of the New song with AI window without a closing line is named by ruling 450 at every opening of any song, and the start and that window don't name it again nor mark it as told, in src/ai/api_verb_route.cpp (`newSongAnswersNotKept`) and src/gui/mainwindow.cpp; cases `unclosedNewSongNotNamedAtStart` (a real kill after the send) in tests/gui/test_mg4803_paid_answer_kept.cpp and `answers_without_closing_line` in tests/ai/budget/api_verb_route_check.cpp per FR-013
- [x] T030 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET by its case, answers_without_closing_line in core.api_verb_route Passed in gate 14, MG-1807 run 20261228T230637Z; plants are T019's run) [US1] Name a booked answer without a closing line, whose text MG-5231 could not store, as an answer not kept; once the person kept, dropped or was told about it, it leaves the open list and its amount stays booked (ruling 498), in src/ai/api_verb_route.cpp; case `answers_without_closing_line` (plants 20 and 23) per FR-005, FR-011, FR-015
- [x] T031 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET by its case, answers_without_closing_line in core.api_verb_route Passed in gate 14, MG-1807 run 20261228T230637Z; plants are T019's run) [US3] Refuse an answer line and a closing line when the record is gone or holds no opening line of the call, inside the record's lock, in src/ai/api_verb_route.cpp; case `answers_without_closing_line` (plants 21 and 22) per FR-010 (contradicts)
- [x] T032 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET by its case, answers_without_closing_line in core.api_verb_route Passed in gate 14, MG-1807 run 20261228T230637Z; plants are T019's run) [US3] Count a gone record with requests in its budget journal, and a record without a call's opening line, as not readable in full, in src/ai/api_verb_route.cpp; case `answers_without_closing_line` (plant 25) per FR-014 (missing)
- [x] T033 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET by its case, answers_notice in core.api_verb_route Passed in gate 14, MG-1807 run 20261228T230637Z; plants are T019's run) [US1] Use MG-4716's title whenever an open request is listed, keep MG-4716's "and N older ones" before the answers (this replaces the wording of T024), and mark only the listed answers as told, in src/ai/api_verb_route.cpp and src/gui/mainwindow.cpp; case `answers_notice` (plants 12 and 13) per FR-005, FR-006 (contradicts)

## Phase 9: Convergence

- [x] T034 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET by its case, keyed_resend (backlog.cap_0078.ac01) Passed in gate 14, MG-1807 run 20261228T230637Z; plants are T019's run) [US3] Refuse a resend of a call whose own reservation is booked in its cost record, also without a closing line, in src/ai/api_verb_route.cpp (`resendRefusal`: reader 5's cost-record check, which the join for gate 13 keeps in place of this feature's own); the last part of case `keyed_resend` in tests/ai/budget/api_verb_route_check.cpp (plant 26) per FR-007
- [x] T035 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET by its case, core.proof_e_flow Passed in gate 14, MG-1807 run 20261228T230637Z; plants are T019's run) [US1] Set back at the start of each Write whether its song and its brief are on the draft line, in src/orchestration/sentence_song.cpp (`sendWrite`); the reply without a chart in tests/core/test_proof_e_flow.cpp (plant 27) per FR-002 (partial)

## Phase 10: Join for gate 13 (MG-5231, ruling 450, MG-5277)

- [x] T036 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET by its cases, storedAnswerNotNamed, damaged_record and test_api_verb_route Passed in gate 14, MG-1807 run 20261228T230637Z) [US1] An answer whose text MG-5231 stored is not named as not kept, for a song with or without a folder, in src/ai/api_verb_route.cpp (`AnswerLines`, `openCallsInKey`); the stored cases in `answers` and the damaged-record case in tests/ai/budget/api_verb_route_check.cpp, and test_api_verb_route's booked head in tests/gui/test_api_verb_route.cpp per FR-015
- [x] T037 (gate 38, run 20261231T112840Z at 61ca852466, C:/GIT/MidiGenesis-tmp/evidence-backup-g38/test-product.log, sha256 29e855712c: backlog.mg_4803.neverSentAmountNamedOnce no. 2317 Passed; independent reader: met, C:/GIT/MidiGenesis-tmp/closeout/reads-low-3-fixed-1231.md, section "MG-4803 T037 and T038", sha256 70e3f89516, read at ee3f57000f) [US4] Give back once, under the cost limit lock, a reservation of the route whose call has no opening line, and name it at the opening, in src/ai/api_verb_route.cpp and src/gui/mainwindow.cpp per FR-016 (MG-5277) (the window case: backlog.mg_4803.neverSentAmountNamedOnce, the status line and the notice, each once)
- [ ] T038 [US4] Case `reserve_without_record` in tests/ai/budget/api_verb_route_check.cpp: a planted stop after `afterReservationForTest` on a song whose record exists gives back 1 line, a second opening 0; a read-only window, a missing record, an opening line there, a damaged or newer line, an answer file of that call, a damaged journal, another window holding the lock, and a studio running since before the reservation keep it (ruling 495); plant: the opening line present and still given back turns it red, per SC-005 and US4 (open, 2026-12-31: the plant is T019's run and hasn't run yet; the test half is met: backlog.mg_5277.reserve_without_record no. 630 Passed in gate 38, C:/GIT/MidiGenesis-tmp/closeout/reads-low-3-fixed-1231.md, section "MG-4803 T037 and T038", sha256 70e3f89516)
- [x] T039 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET by reading, the contract's lines 62-67 and rows 6.2/6.4 equal the product's words; the task asks for a list, not a run) [US4] List the words that name an amount given back for the owner in specs/4803-mg-4803-paid-answer-kept/contracts/answer-line-and-notice.md and C:/GIT/MidiGenesis-tmp/closeout/words-4803-4666-g13.md

## Phase 11: Outside reading of 9336aaa938 (closeout/converge-4803-g14.md) and rulings 494, 495, 498

- [x] T040 [US3] Ruling 494: write MG-5231's answer line through `lineOfCall` in src/ai/api_verb_route.cpp (`storeAnswer`); case `answer_record_gone` in tests/ai/budget/api_verb_route_check.cpp: a record removed between the send and the answer is not made again, the answer stays in the reply and its file, the next send is refused with `route.api.record_missing` and nothing is sent; a record put in its place gets no line, per FR-010
- [x] T041 [US1] S1: the answers' title when no request is listed, also beside a damaged or newer line or an unreadable folder; an amount held for an unlisted request or a missing record keeps MG-4716's title, in src/ai/api_verb_route.cpp (`reopenNoticeText`); case `answers_notice`, per FR-005
- [x] T042 [US1] P1: an answer that came, couldn't be stored, and whose studio stopped before the settlement is named once as an answer not kept and stays listed with its held amount, in src/ai/api_verb_route.cpp (`AnswerLines`, `openCallsInKey`); case `answer_stopped_before_settle` (a real stop in a child), per FR-005
- [x] T043 [US2] A window case with MG-5231's write working (the product's normal path): the song opened again after a stored answer shows no answers notice, and closing the panel writes `file`, in tests/gui/test_mg4803_paid_answer_kept.cpp, per FR-002, FR-015 and SC-002
