# Outside converge: MG-4399

- date 2026-12-24
- commit fc642405e1
- batch batch-00
- outcome gaps (1)

Entry points (studio window, Composer session panel): a run started from the panel (`startFromBrief` src/gui/composer_session.cpp:290,
`startFromPlan` :362, `startFromPlanText` :378 -> `mayReplaceSession` :310/:397 -> :568); answers stored as they arrive (:631, `persist`
:1086, :1205-1217); a save of the song (File > Save or any save) -> `StudioDocument::saveStateChanged` -> retry :241-246 ->
`saveUnsavedAnswers` :1135-1177; Edit > Retry save (src/gui/mainwindow.cpp:1084-1088); closing the window `MainWindow::closeEvent`
mainwindow.cpp:3605 -> `mayStopSessionRequest` :3528 (:3618) -> `mayLoseSessionAnswer` :3587 (:3622); stop/Cancel/offline ->
`finishCancelled` src/orchestration/coordinator.cpp:912, :998.
Tests: 12 cases `backlog.mg4399.ac01..ac12` (tests/qt/CMakeLists.txt:2109-2123, `mg_studio_tests test_unsaved_answer_kept SLOT`, source
tests/gui/test_unsaved_answer_kept.cpp, offscreen, scripted stand-in model, the song file locked by the test) plus the whole program
`test_unsaved_answer_kept`; all tier_gate, Passed in gate 2.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 retry after every save; store each answer as it arrives during a run | composer_session.cpp:241-246 -> :1135; mainwindow.cpp:1088; during a run :631, :1205 | backlog.mg4399.ac01_saved_with_the_song, ac02_saved_after_an_edit, ac08_closing_during_a_run; tier_gate; Passed | "The answer that could not be saved before is saved in the song now. It can be approved or rejected." (:1175); checked ("is saved in the song now", test :269, :300) | no |
| FR-002 stored on the version it was made from; song unchanged | composer_session.cpp:1086 (`persist`), :840 (`runBase_`) | ac02_saved_after_an_edit; ac08; Passed | - | no |
| FR-003 status says stored / keeps saying what isn't, without growing | composer_session.cpp:1106-1117, :1175-1177 | ac01 (status before and after), ac04_closing_asks (status after a failed try); Passed | as FR-001 | no |
| FR-004 close tries once more, then asks; default/Escape keep; paid request asked first; stopped run lists what arrived | mainwindow.cpp:3605 -> :3618 -> :3622 -> :3587-3603 (`saveUnsavedAnswers` first :3590); coordinator.cpp:912 | ac04_closing_asks, ac05_closing_saves_first, ac06_closing_asks_without_a_place, ac08, ac09_closing_during_a_paid_request, ac10_stopping_keeps_what_arrived, ac11_decided_plan_is_not_unsaved; Passed | default and Escape = "Go back" (test :375-379, :518) | no |
| FR-005 titles and buttons | mainwindow.cpp:3591-3603 ("The AI's answer isn't saved", "Discard the answer", "Go back"); `askToStopRequests` :3572, called from :3541 ("The AI is still working", "Stop the request and close", "Keep the window open") | ac04 (:379), ac09 (:547-548, :552-556); Passed | all six strings; checked | no |
| FR-006 new session never replaces an unsaved answer without a question | song folder: composer_session.cpp:568-575 (try to save, else "Not started: ... Nothing was sent."); without a song folder or read-only: :570 skips the check, so the start proceeds and the waiting answer is replaced without a question | ac07_start_keeps_the_answer (writable folder); Passed. No test without a song folder or read-only | "Not started: %n change(s) of the last AI answer are not saved in the song yet. ... Nothing was sent."; checked in ac07 | yes: the question without a song folder / read-only (Go back, Save as..., Discard the answer) is not built; the spec assigns it to MG-4441 |
| FR-007 nothing sent by this | the paths above call no provider | every case counts the stand-in's requests; Passed | - | no |
| FR-008 no false "listed/saved" after a run with nothing approvable | composer_session.cpp:1336 | ac03_nothing_to_list; Passed | "The answer that could not be stored brought no change that can be approved."; checked | no |
| FR-009 the rest as today | n/a | gate 2 product suite, incl. the MG-4103 and composer session neighbours, passed (T015 still unticked) | - | no |
| FR-010 guide | n/a (doc): docs/guides/ai-composer.md:80-88 ("every later save of the song (also **Edit > Retry save**) tries to store it again ... **Go back** ... **Discard the answer** ... whether to stop it") | n/a | guide passage (T012 unticked, text present) | no |
| SC-001 1 save stores all, with and without an edit | as FR-001/FR-002 | ac01, ac02; Passed | - | no |
| SC-002 1 question or 0; 0 lost without Discard; during a run; with/without folder | as FR-004 | ac04, ac05, ac06 (without a place to save), ac08, ac09; Passed | - | no |
| SC-003 0 requests | as FR-007 | all cases; Passed | - | no |
| SC-004 every plant fails its case | n/a (process): C:/GIT/MidiGenesis-tmp/spec-handover/planted-4399-*.patch, logs C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/plants-table.txt, plants-table-2.txt (T014) | n/a | - | no |
| SC-005 guide names both questions | as FR-010 | n/a | - | no |
| Edge: answer from a song without a folder, folder opened later | composer_session.cpp:1077 | ac12_other_song_keeps_its_own; Passed | - | no |
| Edge: Windows log-off with an unsaved answer | not built (spec: MG-4441, MG-4451) | none | - | (out of this feature's code by the spec; not counted) |

## Gaps

1. FR-006 (lost work): in a song without a song folder, or one opened read-only, starting a new composer session replaces a waiting AI
   answer without any question (composer_session.cpp:570 applies the check only to a writable folder). The spec gives the question to
   MG-4441, so the FR of this feature is met only for a writable song folder.

No Convergence phase was appended: the remaining work is owned by MG-4441 by the spec's own words, so it belongs in that feature, not as
a new task here. Lost work: gap 1 (a paid answer can be dropped without a question in a song without a folder).

## Earlier converge (author's, kept)

# Converge: MG-4399 (an unsaved AI answer is tried again and never lost without a question)

Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/.

| Item | Code | Test | Result |
|---|---|---|---|
| FR-001 tried again after every save | src/gui/composer_session.cpp:233, src/gui/composer_session.cpp:1091 | tests/gui/test_unsaved_answer_kept.cpp:243 savedWithTheSong; tests/gui/test_unsaved_answer_kept.cpp:270 savedAfterAnEdit | pass (own-5.log, plants-table.txt) |
| FR-002 stored on its own version | src/gui/composer_session.cpp:1025; during a run src/gui/composer_session.cpp:575, src/orchestration/coordinator.cpp:1032 | tests/gui/test_unsaved_answer_kept.cpp:270 savedAfterAnEdit; tests/gui/test_unsaved_answer_kept.cpp:490 closingDuringARun | pass (own-5.log, plants-table.txt) |
| FR-003 the status | src/gui/composer_session.cpp:1106 | tests/gui/test_unsaved_answer_kept.cpp:243 savedWithTheSong | pass (own-5.log, plants-table.txt) |
| FR-004 closing tries, then asks | src/gui/mainwindow.cpp:3243, src/gui/mainwindow.cpp:3273, src/gui/mainwindow.cpp:3206, src/orchestration/coordinator.cpp:913, src/gui/composer_session.cpp:632 | tests/gui/test_unsaved_answer_kept.cpp:353 closingAsks; tests/gui/test_unsaved_answer_kept.cpp:384 closingSavesFirst; tests/gui/test_unsaved_answer_kept.cpp:442 closingAsksWithoutAPlaceToSave; tests/gui/test_unsaved_answer_kept.cpp:490 closingDuringARun; tests/gui/test_unsaved_answer_kept.cpp:522 closingDuringAPaidRequest; tests/gui/test_unsaved_answer_kept.cpp:563 stoppingKeepsWhatArrived; tests/gui/test_unsaved_answer_kept.cpp:583 decidedPlanIsNotUnsaved | pass (own-5.log, plants-table.txt) |
| FR-005 the same question as the other AI windows | src/gui/mainwindow.cpp:3250, src/gui/mainwindow.cpp:3217 | tests/gui/test_unsaved_answer_kept.cpp:353 closingAsks; tests/gui/test_unsaved_answer_kept.cpp:522 closingDuringAPaidRequest | pass (own-5.log, plants-table.txt) |
| FR-006 a new session keeps the answer | src/gui/composer_session.cpp:516 | tests/gui/test_unsaved_answer_kept.cpp:651 startKeepsTheAnswer | pass (own-5.log, plants-table.txt) |
| FR-007 nothing is sent | none of the functions above has a connection to a model | tests/gui/test_unsaved_answer_kept.cpp:243 savedWithTheSong; tests/gui/test_unsaved_answer_kept.cpp:353 closingAsks; tests/gui/test_unsaved_answer_kept.cpp:651 startKeepsTheAnswer (the stand-in counts) | pass (own-5.log, plants-table.txt) |
| FR-008 no false "listed" | src/gui/composer_session.cpp:1272 | tests/gui/test_unsaved_answer_kept.cpp:315 nothingToList | pass (own-5.log, plants-table.txt) |
| FR-009 the rest as today | - | the neighbour tests of tasks.md | pass for the session tests (own-5.log); the full neighbour, list and guide tests are open |
| FR-010 the guide | docs/guides/ai-composer.md:78 | by reading | read; the docs tests have not run on this branch |
| SC-001 1 save stores all | as FR-001, FR-002 | tests/gui/test_unsaved_answer_kept.cpp:243 savedWithTheSong; tests/gui/test_unsaved_answer_kept.cpp:270 savedAfterAnEdit | pass (own-5.log, plants-table.txt) |
| SC-002 1 question or 0 | as FR-004 | tests/gui/test_unsaved_answer_kept.cpp:353 closingAsks; tests/gui/test_unsaved_answer_kept.cpp:384 closingSavesFirst; tests/gui/test_unsaved_answer_kept.cpp:490 closingDuringARun | pass (own-5.log, plants-table.txt) |
| SC-003 0 requests | as FR-007 | as FR-007 | pass (own-5.log, plants-table.txt) |
| SC-004 every plant fails its case | C:/GIT/MidiGenesis-tmp/spec-handover/planted-4399-*.patch | quickstart.md | pass (plants-table.txt, plants-table-2.txt); one plant is a second route, see quickstart.md |
