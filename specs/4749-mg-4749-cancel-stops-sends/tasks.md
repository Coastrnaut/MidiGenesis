# Tasks: Cancel, Pause and Save & close stop the run that is sending

**Input**: Design documents from `/specs/4749-mg-4749-cancel-stops-sends/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/run-send-gate.md

**Tests**: asked for in the spec (SC-001..SC-006); each story starts with its tests.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [x] T001 Register the new core check and window test in tests/composer_controls.cmake and tests/qt/CMakeLists.txt

## Phase 2: Foundational (blocks all stories)

- [x] T002 Core check in tests/core_standalone/run_send_gate_check.cpp: go, wait, stop, stored statuses "active, no open pause: go; paused, or a pause request without settle or resume after it: wait; cancelled, completed, interrupted, or a cancel record exists: stop; not there or unreadable: stop", one in-flight count, and stop while waiting
- [x] T003 Send gate and stored-status reader in include/midigenesis/orchestration/run_send_gate.h and src/orchestration/run_send_gate.cpp
- [x] T004 Ask before a repeat after a rate limit: include/midigenesis/ai/provider.h, src/ai/keys/budget.cpp, with a check in tests/core_standalone/run_send_gate_check.cpp; the request hash is the same with and without the question (FR-014)
- [x] T005 Ask before a tool turn is recorded as sent: include/midigenesis/ai/toolloop.h, src/ai/provider/toolloop.cpp, src/orchestration/roles/role_tool_session.cpp, with a check in tests/core_standalone/run_send_gate_check.cpp
- [x] T006 Ask before each role: include/midigenesis/orchestration/coordinator.h, src/orchestration/coordinator.cpp
- [x] T007 The run's provider gate asks the send gate, and the service owns one gate per run with the stored-status read: src/gui/composer_session.h, src/gui/composer_session.cpp

## Phase 3: User Story 1 - Cancel run stops the paid requests (P1) MVP

**Goal**: after Cancel run nothing more is sent, and the text is true. **Independent test**: count requests after a cancel through the window.

- [x] T008 [US1] Window tests in tests/gui/test_run_controls_stop_sends.cpp: cancel during call 1, between two roles, inside a tool loop; the stored status alone; an unreadable status; another song opened during a run
- [x] T009 [US1] Cancel run acts on the run first and stores second in src/gui/session_controls_bar.cpp; the run is handed to the bar in src/gui/studio_shell.cpp
- [x] T010 [US1] "Run cancelled." only when no request is under way, else the existing stopping text, in src/gui/session_controls_bar.cpp
- [x] T011 [US1] Cancel step sends no plan repair after a cancel in src/gui/ai_song_flow.cpp, with a test in tests/gui/test_run_controls_stop_sends.cpp

## Phase 4: User Story 2 - Pause and Save & close (P1)

**Goal**: the request under way finishes, nothing new starts, Resume goes on once. **Independent test**: count requests with and without a pause.

- [x] T012 [US2] Window tests in tests/gui/test_run_controls_stop_sends.cpp: Pause during call 1, Resume to the end with the same number of requests, Save & close, and a song opened again after a pause
- [x] T013 [US2] Pause, Resume and Save & close act on the run in src/gui/session_controls_bar.cpp and src/gui/composer_session.cpp
- [x] T014 [US2] A store that fails leaves the run held or stopped and says so in src/gui/session_controls_bar.cpp, with a test in tests/gui/test_run_controls_stop_sends.cpp

## Phase 5: User Story 3 - The controls act on the run that is sending (P1)

**Goal**: the tab follows and names the run. **Independent test**: a tab built before the run starts stops it.

- [x] T015 [US3] Window tests in tests/gui/test_run_controls_stop_sends.cpp: a tab built before the run, a tab that showed another session, a run without a saved session
- [x] T016 [US3] The bar follows the service and names the run in src/gui/session_controls_bar.h and src/gui/session_controls_bar.cpp
- [x] T017 [US3] A run from the Session tab is not tied to an earlier AI song session in src/gui/composer_session.cpp

## Phase 6: User Story 4 - A cancelled run is not offered again (P2)

**Goal**: Resume interrupted run never offers or resumes a cancelled run. **Independent test**: cancel, look at Resume now and after opening the song again.

- [x] T018 [US4] Window tests in tests/gui/test_run_controls_stop_sends.cpp: cancelled is not offered now or after opening the song again; paused can be resumed and sends no answered turn again
- [x] T019 [US4] The session status decides about Resume interrupted run in src/gui/composer_session.cpp

## Phase 7: Polish

- [x] T020 Describe the buttons in docs/guides/ai-composer.md
- [x] T021 Plants: the bar without the service, and the stored-status check removed; both red in tests/gui/test_run_controls_stop_sends.cpp, then restored and green
- [x] T022 List each place that starts a paid run with its stop button, and what closing the window, opening another song and changing the account do, from src/gui and src/orchestration, in the report
- [x] T023 Run the feature tests and the area tests of tests/composer_controls.cmake and tests/qt/CMakeLists.txt (Logs: gate 9, MG-1807 run 20261227T051050Z at 609765cd20; `test_workspace_archive_large`, which the gate leaves out, passed alone at 208525ac6c on 27 December; `fullsong.fsc_qualify_local` skips itself without a local model.)
- [x] T024 Generated lists in a separate last commit (ticked 2026-12-26 from the log join-r2/g9/summary.txt, 23:16 to 23:18: UI inventory, interface index and test audit renewed on 808b34c2de; they are the last commit of gate 9's candidate)

## Phase 8: Repairs after research's judgement J4749

- [x] T025 [US2] Ask again once a request has its turn, and give the turn back while paused (FR-002): `SendAsk`, `SendAnswer` in include/midigenesis/ai/provider.h, `GatedRequest` in src/orchestration/run_send_gate.cpp, `OneAtATime` in src/gui/ai_connection.cpp; test pauseWhileAnotherRequestRuns in tests/gui/test_run_controls_stop_sends.cpp
- [x] T026 [US2] Resume compares the song by Approve's rule before the stored pause is lifted (FR-005) in src/gui/composer_session.cpp and src/gui/session_controls_bar.cpp; test resumeAfterAnEdit in tests/gui/test_run_controls_stop_sends.cpp
- [x] T027 [US2] Test noAnswerIsPaidTwice in tests/gui/test_run_controls_stop_sends.cpp: single requests and tool turns, the studio closed and its program killed, "the requests before and after it add up to those of the same run without an interruption" (SC-007)
- [x] T028 [US2] Single answers are recorded in a run that can be resumed (FR-016): `sendRecorded` in src/orchestration/durable_role_loops.cpp, used in src/orchestration/coordinator.cpp and src/orchestration/roles/role.cpp; every answer's proposals are stored in src/gui/composer_session.cpp
- [x] T029 [US2] Closing ends a held run, waits and stores its answers (FR-015) in src/gui/mainwindow.cpp and src/gui/composer_session.cpp; test saveAndCloseDuringAPaidRequest in tests/gui/test_run_controls_stop_sends.cpp
- [x] T030 [US3] Another song opened: the run is stopped and the bar of the song before is off (FR-017) in src/gui/studio_shell.cpp and src/gui/composer_session.cpp; test otherSong in tests/gui/test_run_controls_stop_sends.cpp
- [x] T031 [US2] A song opened again shows a started run without a running task as waiting for Resume (FR-019), and Pause records it as resumed (FR-018), in src/gui/session_controls_bar.cpp; test openedAgain in tests/gui/test_run_controls_stop_sends.cpp
- [x] T032 Plants, one at a time, each red in tests/gui/test_run_controls_stop_sends.cpp and then restored: Pause without the run, Save & close without the run, no question after the turn, Resume without the comparison, a single answer not recorded (SC-006)

## Phase 9: Repairs after J4749b and sweep U

- [x] T033 [US3] Stop the run when another song or branch is shown (FR-017): `followShownSong` in src/gui/composer_session.cpp, `StudioDocument::shownSong` in src/gui/document.cpp; test otherSong in tests/gui/test_run_controls_stop_sends.cpp, for Open project, New, Import MIDI and Undo, "with a song folder and without one", counting requests and stops
- [x] T034 [US3] Ask directly before each request whether the run's song, folder and branch are shown (FR-017): the status reader in `openSendGate`, src/gui/composer_session.cpp; test songAskedAlone in tests/gui/test_run_controls_stop_sends.cpp, with every signal of the document disconnected
- [x] T035 [US3] Store late answers and the resume record on the run's own branch (FR-020): `StudioDocument::saveDraftOn` in src/gui/document.cpp, `followRecord`, `saveResumeRecord` and `settleResumeRecord` in src/gui/composer_session.cpp; tests lateAnswerIsKept and anotherBranch in tests/gui/test_run_controls_stop_sends.cpp
- [x] T036 [US3] Name the run when its song is shown again, or say that its answers could not be stored (FR-020): `tellLeftSong` in src/gui/composer_session.cpp; tests lateAnswerIsKept and otherSong in tests/gui/test_run_controls_stop_sends.cpp
- [x] T037 [US4] Offer Resume interrupted run for "the same song with the same locks" on the run's own branch (FR-010): `resumeInfo` in src/gui/composer_session.cpp; test anotherBranch in tests/gui/test_run_controls_stop_sends.cpp
- [x] T038 [US2] Compare the branch at Resume (FR-005) and refuse Reject of the plan by the same comparison (FR-021) in src/gui/composer_session.cpp; tests resumeOnAnotherBranch and rejectThePlanInAnotherSong in tests/gui/test_run_controls_stop_sends.cpp
- [x] T039 [US3] Change on purpose the tests that expected the old behaviour: tests/gui/test_composer_session.cpp (anotherSongIsNotFollowed), tests/gui/test_mg4103_composer_keeps_each.cpp (branchChangeStops), tests/gui/test_unsaved_answer_kept.cpp (closingAsksWithoutAPlaceToSave)
- [x] T040 Plants, one at a time, each red in tests/gui/test_run_controls_stop_sends.cpp and then restored: a late answer that Resume does not find, the question about song and branch taken out, the resume record written on the branch shown, no stop when another song is shown, Reject without the comparison (SC-006)

## Phase 10: A stored place for each paid answer, and changed locks (ruling 300)

- [x] T041 [US1] `ai::mayCharge` in src/ai/provider/provider.cpp and the mark `recorded` on a request, set in src/workspace/durable_tool_loop.cpp (FR-022)
- [x] T042 [US1] `ensureRoleTasks`, `answerSession` and the refusal `orch.run.no_place` in src/orchestration/durable_role_loops.cpp; check "stored place" in tests/core_standalone/run_send_gate_check.cpp (FR-022)
- [x] T043 [US1] `placeForAnswers` before the consent question, `recordingRunner` also with the tools off, and the refusal at the run's gate in src/gui/composer_session.cpp and src/orchestration/coordinator.cpp (FR-022)
- [x] T044 [US1] Tests everyPaidAnswerHasAPlace, switchedOffWorkHasAPlace (bass and rhythm switched off in the plan), noPlaceNoPaidRequest and the paid rows of noAnswerIsPaidTwice (closed, and ended by force) in tests/gui/test_run_controls_stop_sends.cpp (FR-022, SC-007, SC-008)
- [x] T045 [US4] `lockNames` and `lockNamesText` in src/workspace/lock_rule.cpp; `base_music` and `base_locks` in the resume record, `lockChangeText` and the Resume button in src/gui/composer_session.cpp; test lockAfterTheRunStarted in tests/gui/test_run_controls_stop_sends.cpp (FR-023)
- [x] T046 [US4] Change on purpose the text that tests/gui/test_composer_resume_run.cpp expects after a lock is added (FR-023)
- [x] T048 [US1] `lastCheck` and `refusedAtLast` in src/ai/provider/provider.cpp, asked in src/ai/keys/budget.cpp, src/gui/ai_connection.cpp and src/gui/composer_session.cpp; `inWindowThread` in src/gui/window_thread.h; check "last check" in tests/core_standalone/run_send_gate_check.cpp and test lastCheckAfterTheTurn in tests/gui/test_run_controls_stop_sends.cpp (FR-024)
- [x] T049 [US3] `sureOfSong` and numbers per version in src/gui/document.cpp; `mayBeItsSong` pauses the run in src/gui/composer_session.cpp; test versionFromBeforeTheRestart (Undo, Restore) in tests/gui/test_run_controls_stop_sends.cpp (FR-017)
- [x] T050 [US3] `Coordinator::planWaits` in src/orchestration/coordinator.cpp; the run's version kept after a lock in src/gui/composer_session.cpp; tests planWaitsOnAnotherBranch and rejectThePlanAfterALock in tests/gui/test_run_controls_stop_sends.cpp (FR-021)
- [x] T051 [US3] `tellOffer` names the run offered on the song shown in src/gui/composer_session.cpp; asserted in lateAnswerIsKept and anotherBranch in tests/gui/test_run_controls_stop_sends.cpp (FR-020)
- [x] T052 [US1] `onNotRecorded` in src/orchestration/durable_role_loops.cpp ends the sends through src/gui/composer_session.cpp; test answerNotRecorded in tests/gui/test_run_controls_stop_sends.cpp (FR-016)
- [x] T053 [US1] `isAnswerTask` in src/orchestration/tasks/task_dag.cpp, left out of `planDigest` (src/orchestration/guided_mode.cpp), the ready tasks, the next action and the end of a session; checks in tests/core_standalone/run_send_gate_check.cpp (FR-022)
- [x] T054 [US2] `SessionControls::noteRun` in src/orchestration/session_controls.cpp, used by `storeRunPause` in src/gui/session_controls_bar.cpp; test planStaysApproved in tests/gui/test_run_controls_stop_sends.cpp (FR-022)
- [x] T055 [US4] `rolesWithoutRecord` in src/orchestration/durable_role_loops.cpp and the question in src/gui/composer_session.cpp; test olderRunAsksBeforeItPaysAgain in tests/gui/test_run_controls_stop_sends.cpp (FR-022)
- [x] T056 [US1] The last question in the `private_check` layer (src/ai/provider/provider.cpp, src/qt/provider_factory.cpp); test lastCheckNextToTheConnection in tests/gui/test_run_controls_stop_sends.cpp (FR-024)
- [x] T047 Plants, one at a time, each red in tests/gui/test_run_controls_stop_sends.cpp and then restored: a paid run without a stored place, a role that gets no task, a changed lock that is not named, the last question left out, and the five faults of J4749c and the four of J4749d (SC-006)

## Phase 11: Repairs after research's rechecks

- [x] T057 [US3] `switchBranch` in src/gui/document.cpp says that a version it brings is not surely the run's song; row "another branch looked at first" of versionFromBeforeTheRestart in tests/gui/test_run_controls_stop_sends.cpp (FR-017)
- [x] T058 [US3] A song opened after the run began is another song: `runLastSong_` in src/gui/composer_session.cpp; test songOpenedOverAnOlderVersion in tests/gui/test_run_controls_stop_sends.cpp, with a line of its own in tests/qt/CMakeLists.txt (FR-017)
- [x] T059 [US1] The failed record is said after every run, with one text for a request and one for an answer, in src/gui/composer_session.cpp; rows "the last answer" and "the second request" of answerNotRecorded in tests/gui/test_run_controls_stop_sends.cpp (FR-016)
- [x] T060 [US3] The texts of a pause name the song or the version, and the row "an older version of the same song" of versionFromBeforeTheRestart holds them, in src/gui/composer_session.cpp and tests/gui/test_run_controls_stop_sends.cpp (FR-017)
- [x] T061 [US1] The role of a lost answer through `onNotRecorded` (src/orchestration/durable_role_loops.cpp) to the text at the end and the offer to resume in src/gui/composer_session.cpp; asserted in answerNotRecorded in tests/gui/test_run_controls_stop_sends.cpp (FR-016)
- [x] T062 [US2] A session of answer tasks asks for no plan approval (src/orchestration/approval_inbox.cpp) and its tasks are not counted (src/orchestration/session_controls.cpp); asserted in planStaysApproved in tests/gui/test_run_controls_stop_sends.cpp (FR-022)
- [x] T063 [US4] The question for an older run says "at least" before the roles in src/gui/composer_session.cpp (FR-022)
- [x] T064 Plants 26 to 30, one at a time, each red in tests/gui/test_run_controls_stop_sends.cpp and then restored: a version from a branch switch taken for the run's song, a song opened later that only pauses the run, a failed last record that is not told, a lost answer that is not named, a plan approval asked for a session of answer tasks (SC-006)

## Phase 12: Repairs after gate 8's check

**Goal**: a busy window holds no request back while its song is as it was, and a pause is stored before it is shown.
**Independent test**: tests windowBusy and changeUnderWay in tests/gui/test_run_controls_stop_sends.cpp, and the older session tests unchanged.

- [x] T065 [US1] The window's thread notes whether the run's song and branch are shown, with the number of the change; the run reads the note and asks the window when the numbers differ or a change is under way (FR-017): `shownMark()` and `ShowsSong` in src/gui/document.h and src/gui/document.cpp, `noteWhere()` and `openSendGate()` in src/gui/composer_session.h and src/gui/composer_session.cpp; tests windowBusy and changeUnderWay in tests/gui/test_run_controls_stop_sends.cpp, registered in tests/qt/CMakeLists.txt
- [x] T066 [US1] The question whether the song changed since the start stores no edit that waits: `songChangedSinceStart()` in src/gui/composer_session.cpp; the older tests in tests/gui/test_composer_session.cpp stay as they are
- [x] T067 [US2] The pause is stored in a transaction of its own and shown only after that (FR-006): `noteRun` in src/orchestration/session_controls.cpp, `holdSends()` in src/gui/composer_session.cpp, `pauseRun` and `closeWithRun` in src/gui/session_controls_bar.cpp
- [x] T068 [US4] The record of a request without tools is named "<run>_<role>-<n>" (data-model.md), and Resume looks for both names: include/midigenesis/orchestration/durable_role_loops.h, src/orchestration/durable_role_loops.cpp; a line in tests/core_standalone/role_loop_resume_check.cpp
- [x] T069 The helpers of tests/gui/test_run_controls_stop_sends.cpp read the song with one reader at a time, start a run that has a plan, and wait until the window knows that the run ended
- [x] T070 One plant for each of T065 to T068, one at a time, each red and then restored (SC-006)

## Dependencies

Phase 12 after Phase 11; T065 before T066; T069 before T070, which is last.

Phase 11 after Phase 10; T064 last.

Phase 10 after Phase 9; T041 before T042 before T043 before T044; T045 before T046; T048 to T056 before T047, which is last.

Phase 9 after Phase 8; T034 before T035; T040 last.

Phase 8 after Phase 6; T027 before T028; T032 last.

T001 and T002-T007 first. US1 before US2 and US3 (same bar). US4 needs only T007. Plants after all stories.

## Parallel Opportunities

T004, T005 and T006 touch different files. Tests of one story share one file and are written in order.

## Implementation Strategy

US1 alone stops the money fault. US2 and US3 close the same gap on the other buttons; US4 last.

## Phase 13: Convergence

- [x] T071 [US2] A stored pause keeps the song's drafts, the record for Resume interrupted run among them, in src/orchestration/pause_resume.cpp; the check after a forced end in tests/gui/test_run_controls_stop_sends.cpp per FR-004 (partial)
- [x] T072 [US1] Run controls show a run as ended only when its end can be told: src/gui/session_controls_bar.cpp, src/gui/composer_session.h per FR-006 (partial)
- [x] T073 Test in tests/gui/test_run_controls_stop_sends.cpp: after a refused Resume an edit that waits to be stored still waits per FR-017, SC-006 (partial)
- [x] T074 [US3] Test in tests/gui/test_run_controls_stop_sends.cpp: Save & close of a run without a saved session stops it, cancels its request once and closes per FR-001, SC-006 (partial)
- [x] T075 A start that is refused for its configuration releases the run's connection objects as every other refusal does, in src/gui/composer_session.cpp per FR-008 (partial)
- [x] T076 The plants of T066 and T068 and that of Save & close without its way to the run are red, and one plant for each of T071 and T072 per SC-006 (partial)

## Phase 14: Convergence

- [x] T077 [US3] A lock that waits for the next autosave is stored before the changes of a run that ended, in `persist()` of src/gui/composer_session.cpp; tests rejectThePlanAfterALock (lock stored and lock waiting), lockDuringARun and endedByForceAfterALock in tests/gui/test_run_controls_stop_sends.cpp per FR-021, US3/AC7 (missing)
- [x] T078 [US3] Test in tests/gui/test_run_controls_stop_sends.cpp: while the lock cannot be stored the changes are not saved, the text says so, and the next save stores both per FR-021 (missing)
- [x] T079 Plants, one at a time, red and then restored: the run's version lost after a stored lock, the waiting lock not stored first, the changes saved without the waiting lock per SC-006 (missing)
