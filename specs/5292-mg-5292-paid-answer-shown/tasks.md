---
description: "Tasks for MG-5292"
---

# Tasks: A paid answer that nothing can store is shown, and nothing closes over it without asking

**Input**: Design documents from `specs/5292-mg-5292-paid-answer-shown/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/lost-answer.md, quickstart.md

**Tests**: asked for by the spec (SC-001 to SC-005, FR-013). "Red first" means: the new window cases run red on the sources of 87a1b92643, the commit before the tests (317f50c6fc).
They find the box by its object name, so that they compile against the old code. The core cases read new fields and can't compile against
the old code; they have no red run of their own, only the plants, which wait for the owner's yes.

**Box rule**: a task is ticked only from an outside reader's written report or a test log, with the source named. No script ticks.

## Phase 1: Setup

- [x] T001 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: the owner's yes of 12-29 18:33 covers words-gate-16.md:107 and after, and the sentences are in the contract) The owner's yes to the sentences W1 to W10 and P1 in `C:/GIT/MidiGenesis-tmp/closeout/words-5292-g15.md` is noted, with changes taken into `specs/5292-mg-5292-paid-answer-shown/contracts/lost-answer.md`. Until then the code may be written with the drafts, but the part doesn't join.
- [x] T002 Outside reader answers `specs/5292-mg-5292-paid-answer-shown/checklists/requirements.md` and `specs/5292-mg-5292-paid-answer-shown/checklists/lost-work.md` item by item; open points go into spec.md or plan.md before T004 begins. (`closeout/converge-5292-g15.md`, first reading sections 3 and 4, "Second reading"; its open point D1 is in spec.md, T013 and T014.)
- [x] T003 (gate 30, run 20261230T205951Z at 1071ab1513, C:/GIT/MidiGenesis-tmp/evidence-backup-g30/test-product.log, sha256 cd67b8a57e: the 33 names backlog.mg5292.<case> no. 3054 to 3086 Passed) Register the new window test `tests/gui/test_unstored_paid_answer.cpp` in `tests/qt/CMakeLists.txt` beside `test_unstored_action_answer` (links Qt6::Sql, offscreen, `RESOURCE_LOCK qt-offscreen`, TIMEOUT 300), one CTest name `backlog.mg5292.<case>` per case below. Both boxes have the same object names, so every case looks inside its own tab.

## Phase 2: Foundational (both places need it)

- [x] T004 (the log of gate 30: core.role_tool_loop_resume no. 240 Passed) `std::string answerForThePerson(const StructuredResponse&)` in `include/midigenesis/ai/provider.h` and `src/ai/provider/provider.cpp`: `text`, or `refusedText` when `text` is empty; then per tool call an empty line, its name and its input as JSON; `contentBlocks` never. Case in `tests/core_standalone/role_loop_resume_check.cpp` "5292 text": words unchanged byte by byte, two calls in order, reasoning left out, empty reply gives an empty text (FR-005).

## Phase 3: User Story 1 - A role's answer that the song can't record is shown (P1)

**Goal**: the Session tab shows the answer in an `AiAnswerBox`. **Independent test**: `ctest -R "backlog\.mg5292\.session"`.

### Tests

- [x] T005 [P] [US1] (the log of gate 30: core.role_tool_loop_resume no. 240 Passed) Core cases "5292 handed on" in `tests/core_standalone/role_loop_resume_check.cpp`: with tools, without tools (`used` true), cut off by the stream with text; each handed on once with role and text; 0 further requests; the budget figures equal those before this feature (FR-001, FR-011, SC-002).
- [x] T006 [US1] (the log of gate 30: backlog.mg5292.session* no. 3054 to 3063 Passed) Window cases in `tests/gui/test_unstored_paid_answer.cpp`: `sessionAnswerShown` (all text, role named, Copy and Save byte-equal, message W1, no "lost"), `sessionUsedAnswerNotShown` (its changes listed, W2, no box), `sessionUsedAnswerAllRefused` (shown), `sessionOtherModelAnswerShown` (refused-answer record fails; a read-only folder takes the same way in the code, but no session with a model starts there, so no case holds it), `sessionNoTextSaysSo` (W1c, no box), `sessionResumedAnswerShown` (a resumed run whose list carries earlier changes of the same role; the new answer isn't recorded and all its changes are refused: shown, no W2), `sessionOfflineChangesDontCount` (the unrecorded answer can't be read and the offline engine's changes are listed: shown), `sessionDecidedOnce` (approve, reject, Cancel and showing the song again neither empty nor refill the box), `sessionDeletedStaysDeleted` (after Delete no box comes back, and no message of either tab points to it), `sessionLeftSong` (another song shown while the run ends: no sentence about stored answers) (FR-001, FR-002, FR-004 to FR-006, SC-001, SC-004).
- [x] T007 [US1] (the log of gate 30: test_run_controls_stop_sends no. 2082, test_safe_questions no. 2085 Passed) Change the expected sentence of `answerNotRecorded` in `tests/gui/test_run_controls_stop_sends.cpp` to W1 or W2, whichever its answer brings; nothing else in the case changes. The row "Answer lost" of `tests/gui/test_safe_questions.cpp` gets the title W9.

### Implementation

- [x] T008 [US1] (the log of gate 30: core.role_tool_loop_resume no. 240 Passed) `oneCall` in `src/ai/provider/toolloop.cpp` keeps `unrecordedAnswer` for every reply whose `answerForThePerson` isn't empty; the usage stays added only for `r.ok`. Adjust the comment of `ToolLoopResult::unrecordedAnswer` in its header.
- [x] T009 [US1] (gate 32, run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: core.role_tool_loop_resume no. 240 Passed) `onNotRecorded` in `include/midigenesis/orchestration/durable_role_loops.h` becomes `std::function<void(const UnrecordedAnswer&)>` with `role`, `reply`, `text`, `used`; both calls in `src/orchestration/durable_role_loops.cpp` (tool loop and `sendRecorded`) fill it; `rolesAskedAgain` still clears it.
- [ ] T010 [US1] `src/gui/composer_session.{h,cpp}`: the run's note keeps one optional `{role, text, used, changes}` (nothing is sent after it) behind its mutex; `keepAnswerFromRun` adds the ids of an answer's changes with a model as author to its entry; `any()` and the stop of the run as before; `keepOtherModelAnswer` gets the role, returns an error for a read-only folder (a song without a folder as today), and on failure puts the text there (FR-001).
- [x] T011 [US1] (the log of gate 30: backlog.mg5292.session* no. 3054 to 3063, freeModelQuestion no. 3077, resumeAsks no. 3079, test_safe_questions no. 2085 Passed) `src/gui/composer_session.cpp`: judge it once in the handler of the run thread's end, before `finishRefresh`: with one of its own `changes` staged in the run's list nothing is shown; otherwise its text becomes `unstoredAnswer_` (text, role title, paid by `ai::mayCharge`). `finishRefresh` only words the message from the verdict: W1, W1c, W2 and W6. `unstoredAnswerPlace()` and its signal; `tellLeftSong` without its sentence about stored answers while the box holds one; W9 and W10 (FR-002, FR-006, SC-004).
- [x] T012 [US1] (the log of gate 30: sessionAnswerShown no. 3054, sessionDecidedOnce no. 3061, sessionDeletedStaysDeleted no. 3062, freeModelQuestion no. 3077 Passed) `ComposerSessionPanel` in `src/gui/composer_session.{h,cpp}`: one `AiAnswerBox` above the status label, filled once per new `unstoredAnswer_` with `{text, "session-" + run id, paid, "", true}`, `setUnused()` and the note W5; Delete in the box empties the service's too, which takes the pointing sentence out of the message; `AiSongFlow` takes it out of the message it copied (FR-004 to FR-007). `AiAnswerBox::ask` in `src/gui/ai_answer_box.cpp`: W8 when the answer isn't `paid` and no draft line is named.

**Checkpoint**: user story 1 can be shown alone.

## Phase 4: User Story 2 - A plan's answer that the song can't store is shown (P1)

**Goal**: the Compose with AI tab shows the plan's text. **Independent test**: `ctest -R "backlog\.mg5292\.plan"`.

### Tests

- [x] T013 [P] [US2] (the log of gate 30: core.llm_song_plan no. 6016, core.plan_continuation no. 6017 Passed) Core cases "5292 unstored text" in `tests/core_standalone/llm_song_plan_check.cpp` (result refused; repair record refused; repair recorded, then its result refused: for a first reply that is only a plan the second answer alone, for one with words around the plan, one without a line "MGL 1" and one over 64 KiB both answers; failure without text; `receive` that throws) and `tests/core_standalone/plan_continuation_check.cpp` (continuation record refused: the first part; result after a continuation refused: both parts in order; everything stored: empty). The continuation is a core case only: the window doesn't switch it on (FR-003, SC-001).
- [x] T014 [US2] (the log of gate 30: backlog.mg5292.plan* no. 3064 to 3070 Passed) Window cases in `tests/gui/test_unstored_paid_answer.cpp`: `planAnswerShown` (W3, byte-equal copy and save), `planRepairNotRecorded` (first answer shown, 0 further requests), `planCancelledAnswerShown` (Cancel while the answer arrives), `planPausedRepairShown` (saving is paused before the repair, and that end can't be stored either), `planWithoutMglShown` (the first reply is a question; the repair's result can't be stored: both shown), `planDeletedMessage` (after Delete W3 no longer points to the box), `planFailureWithoutText` (W4, no box) (FR-003 to FR-006, SC-001, SC-002, SC-004).
- [x] T015 [US2] (the log of gate 30: test_ai_song_flow no. 1759 Passed; at 1071ab1513 no case of tests/gui reads the old words) `tests/gui/test_ai_song_flow.cpp` stays green unchanged: at 87a1b92643 no case reads "so it is not shown". Look again on the merged tip; a case that reads it by then gets W3 or W4.

### Implementation

- [x] T016 [US2] (the log of gate 30: core.llm_song_plan no. 6016, core.plan_continuation no. 6017 Passed) `PlanAsk::unstoredText` in `include/midigenesis/orchestration/llm_song_plan.h`; `SongSessionPlanner::receive` in `src/orchestration/llm_song_plan.cpp` adds this reply's `answerForThePerson` before anything is stored (directly after a cut-off part, else after an empty line), empties it after a stored result, after a recorded repair only when `check.sentMgl` equals the whole reply, and keeps the first part after a recorded continuation.
- [ ] T017 [US2] `AiSongFlow::onReply` in `src/gui/ai_song_flow.cpp`: one helper for all three `receive` calls (the reply, after Cancel, the paused repair) that also catches `std::exception`; on an error it takes `ask_->unstoredText`, says W3 or W4 and ends the question as today; the text is emptied where `ask_` is set for a new question.
- [x] T018 [US2] (the log of gate 30: planAnswerShown no. 3064, planDeletedMessage no. 3069, closeAsksPlan no. 3072 Passed) `AiSongFlowPanel` in `src/gui/ai_song_flow.{h,cpp}`: one `AiAnswerBox` above the status label, `{text, "plan-" + attempt id, paid by `ai::mayCharge`, "", true}` and `setUnused()`; when it becomes empty, the pointing sentence of W3 goes (FR-004, FR-006, FR-007).

**Checkpoint**: user stories 1 and 2 each work alone.

## Phase 5: User Story 3 - Nothing closes over the answer without asking (P1)

**Goal**: closing and the next request ask first. **Independent test**: `ctest -R "backlog\.mg5292\.(close|next|other)"`.

### Tests

- [x] T019 [US3] (gate 31, run 20261230T222057Z at 7a6ffd4fdd, C:/GIT/MidiGenesis-tmp/evidence-backup-g31/test-product.log, sha256 690cf4d1ce: closeAsksSession no. 3074, closeAsksPlan no. 3075, closeAsksBothOnce no. 3076, closeBeforeTheEndIsToldAsks no. 3077, closeDuringTheRunAsks no. 3078, endOfWindowsSessionAsksNothing no. 3079, freeModelQuestion no. 3080, test_verb_reply_kept no. 2154, test_ai_verbs_gui no. 1763 Passed) Window cases in `tests/gui/test_unstored_paid_answer.cpp`: `closeAsksSession`, `closeAsksPlan` (one question; Go back keeps window and text; Save, then 0 questions; saved file changed: asked again; Discard closes), `closeAsksBothOnce`, `closeBeforeTheEndIsToldAsks` and `closeDuringTheRunAsks` (reading C1), `endOfWindowsSessionAsksNothing`, `freeModelQuestion` (a free local stand-in: W8, not "paid for") (FR-004, FR-008, SC-003). `test_verb_reply_kept` and `test_ai_verbs_gui` stay green: their paid answers keep today's question.
- [x] T020 [US3] (gate 31, 7a6ffd4fdd, the log of T019: nextSessionAsks no. 3081, resumeAsks no. 3082, nextPlanAsks no. 3083, retryAsks no. 3084, offlineStartLeavesTheBox no. 3085, refusedConsentLeavesTheBox no. 3086, approvedPlanGoBack no. 3087 Passed) Window cases in the same file: `nextSessionAsks`, `resumeAsks`, `nextPlanAsks`, `retryAsks` (Go back: 0 requests, no new record in the song, no booking, text still there; Discard: box empty when the request begins), `offlineStartLeavesTheBox`, `refusedConsentLeavesTheBox` (the start goes on offline), `approvedPlanGoBack` (Approve plan in Compose with AI: the Session tab is in front with the question; Go back: the plan is approved, no run, W7 in both tabs, Start generation offered) (FR-009, FR-011).
- [x] T021 [US3] (the log of gate 30: otherSongLeavesTheBox no. 3085, textIsInNoFile no. 3086 Passed) Window case `otherSongLeavesTheBox` in the same file: new song, another branch, Undo and Redo leave both boxes; case `textIsInNoFile`: no file under the song folder or the test's data folder holds a marker word of the answer (FR-007, FR-010, SC-005).

### Implementation

- [x] T022 [US3] (gate 31, 7a6ffd4fdd, the log of T019: nextSessionAsks no. 3081, resumeAsks no. 3082, refusedConsentLeavesTheBox no. 3086, approvedPlanGoBack no. 3087 Passed) `ComposerSessionService::setAnswerDropCheck` in `src/gui/composer_session.{h,cpp}`, set by the panel: when a question is needed, first a signal that brings the Session tab to the front (connected in `src/gui/studio_shell.cpp`), then `mayDrop(Leave::Send)`; asked in `start()` after the check whether saving works and before the consent question (with a model, not resuming), and in `resumeRun()` beside MG-5022's check; status W7; `unstoredAnswer_` is emptied just before `runAsync()` of a start or a resume whose run really has a model (`cfg.provider`), so not when a refused consent goes on offline.
- [x] T023 [US3] (gate 31, 7a6ffd4fdd, the log of T019: nextPlanAsks no. 3083, retryAsks no. 3084 Passed) The same question in `clearedToSend` of `src/gui/ai_song_flow.cpp`, after the check for a busy flow and before the brief is saved, for a plan, a new plan and a retry.
- [x] T024 [US3] (gate 31, 7a6ffd4fdd, the log of T019: backlog.mg_4448.ac03 no. 3055 (closingAsksActionBeforePlan), closeAsksSession no. 3074, closeAsksPlan no. 3075, closeBeforeTheEndIsToldAsks no. 3077, endOfWindowsSessionAsksNothing no. 3079 Passed) `mayLoseAnswer()` of both panels and their two calls in `MainWindow::closeEvent` (`src/gui/mainwindow.cpp`), after the AI actions and before `mayLoseSessionAnswer()`, not when Windows ends the session, with the tab brought to the front; "Not closed: an answer of the AI is only in this window." `mayStopSessionRequest` waits until the run's end is told (`endNotToldYet()`), so that an answer of the last moment is asked about.

## Phase 6: Polish

- [x] T025 [P] (the log of gate 30: ux.capability_map no. 3615 Passed; the rows aiAnswer* and aiVerbReply* name both tabs) Rows for the box's controls in the Session tab and the Compose with AI tab in `tools/repo_check/data/ux/capability-map.md`.
- [x] T026 [P] (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: docs/guides/ai-composer.md:248) User guide paragraph P1 in `docs/guides/ai-composer.md`, after T001. It isn't in this branch: it goes in a docs commit of its own, because it waits for the owner's yes.
- [ ] T027 Plants P1 to P15 of plan.md as patches in `C:/GIT/MidiGenesis-tmp/spec-handover/mg-5292/`; `git apply --check` passes. They run only after the owner's own yes; the log then goes beside them.
- [ ] T028 Red run: the window cases of T006, T014, T019 and T020 on the sources of 87a1b92643 (the program commit 2a90791b90 taken back); log kept. The two cases of reading C1 have their red run on the commit of their tests (e625f1b4cc). A case that is green at once is named with its plant.
- [x] T029 (the log of gate 30, on the joined tree: all 14 tests that the two patterns name Passed) Green run of quickstart.md steps 2 and 3 on the finished branch; log kept.
- [x] T030 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: the rows are in tests/test-audit.tsv; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: governance.interface_index no. 877 Passed) The lead renews the generated lists (test audit, interface list, UX inventory) for the names of T003, `answerForThePerson`, `UnrecordedAnswer` and `PlanAsk::unstoredText`; proof: their rows at the gated commit.

## Dependencies & Execution Order

- T001 and T002 come first; T002 before T004. T003 before every window case.
- T004 before T008, T009 and T016.
- User story 1: T005 to T007, then T008, T009, T010, T011, T012 in this order.
- User story 2: T013 to T015, then T016, T017, T018. It needs nothing of user story 1.
- User story 3 needs the box of each place (T012, T018).
- T025 and T026 at any time after T012 and T018; T027 to T030 last.

## Parallel Example

```text
T005 (role_loop_resume_check.cpp) and T013 (llm_song_plan_check.cpp, plan_continuation_check.cpp)
T025 (capability-map.md) and T026 (ai-composer.md)
```

## Implementation Strategy

Smallest useful step: Phases 1 to 3 (a role's answer is shown, copied, saved). Then user story 2, then user story 3. All three join together:
without the question at closing, showing the answer is only half of ruling 497. One commit per task or per pair of test and code.
