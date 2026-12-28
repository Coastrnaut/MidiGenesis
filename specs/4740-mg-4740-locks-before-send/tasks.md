# Tasks: Locks are checked before an AI request for a song change is sent

**Input**: Design documents from `specs/4740-mg-4740-locks-before-send/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/locks-before-send.md

**Tests**: requested; stand-ins answer, nothing leaves the computer. All code is written before the first build.

## Phase 1: Setup

- [x] T001 Merge the shared check before a plan request (MG-1316, 34a0820e4a) and register the new test files in tests/core/CMakeLists.txt and the CMake file of tests/gui

## Phase 2: Foundational

- [x] T002 Write `SendReach` and `lockInTheWayOfSend` in include/midigenesis/workspace/lock_send_check.h and src/workspace/lock_send_check.cpp: trial changes judged by `checkLockRule`, no rule of its own, nothing stored (FR-002, FR-004, FR-011)
- [x] T003 [P] Test the function in tests/core/test_lock_send_check.cpp: each kind of lock, partly locked reach, time and edit locks, single notes, unreadable region locks, no lock, nothing to try, the person's reason not shown, 10,000 notes with every section locked under 1 s (SC-006)

## Phase 3: User Story 1 - Write on a song with a lock costs nothing (P1)

**Goal**: no paid request for a new song that the open song cannot take. **Independent test**: lock a track, press Write, read count, records and message.

- [x] T004 [US1] Check the locks of the open song and of the run's draft in `startRun` and `refuseBefore` in src/orchestration/sentence_song.cpp (code `proof_e.locked`), and before each repair request in `sendWrite`; name the code in include/midigenesis/orchestration/sentence_song.h (FR-001, FR-003, FR-005, FR-006)
- [x] T005 [US1] Say in src/gui/brief_editor.cpp that a repair request was not sent because of a lock, with its name
- [x] T006 [US1] Check Create in `buildVerbRequest` in src/ai/verbs.cpp against the open song that src/gui/ai_verb_panel.cpp hands over (code `ai.verb.locked`)
- [x] T007 [US1] Add `setNextRequestCheck` to `SongSessionPlanner` in src/orchestration/llm_song_plan.cpp and its header: asked before a repair or continuation request is recorded; a text ends the attempt with its reasons and kept text and no further request
- [x] T008 [US1] Set it in src/gui/ai_song_flow.cpp with the lock test that `clearedToSend` uses, and show the refusal (contract wording 4)
- [x] T009 [P] [US1] Test brief, Write, a lock after the preview, unlock and ask again, the repair request, and a lock set while Write is under way (the paid song stays on its draft, FR-009) in tests/core/test_proof_e_flow.cpp
- [x] T010 [P] [US1] Test the repair request of the AI song page in tests/gui/test_ai_song_flow.cpp: a lock set while the first answer is held, 0 further requests, the first answer kept

## Phase 4: User Story 2 - A change of locked bars or lanes costs nothing (P1)

**Goal**: no paid request when everything in reach is locked. **Independent test**: lock the section, prepare, read count and message.

- [x] T011 [US2] Check Section edit and Global change in `buildVerbRequest` in src/ai/verbs.cpp with the reach of data-model.md
- [x] T012 [US2] Ask again in `confirmSend` in src/gui/ai_verb_panel.cpp, before and after its questions; the lock is named before the message of a changed song
- [x] T013 [US2] Check a provider action in `ContextActionService::preview` in src/orchestration/contextual_actions.cpp (code `ctx.locked`), hand `stillAllowed` over with the call, and show the reason in the state text
- [x] T014 [US2] Ask `stillAllowed` before each request in `contextReply` in src/gui/ai_connection.cpp, and take back a refused preview in src/gui/context_action_dialog.cpp
- [x] T015 [P] [US2] Test the builder in tests/core/test_ai_verbs.cpp: locked section, locked lanes, Global change, Create
- [x] T016 [P] [US2] Test Section edit, Vary, Regenerate, several alternatives and a lock after the preview in tests/gui/test_ai_verbs_gui.cpp and tests/gui/test_mg4443_actions_reach_the_model.cpp

## Phase 5: User Story 3 - A lock somewhere else does not get in the way (P1)

**Goal**: no request is refused that the commit could take. **Independent test**: lock another track, send, one request with the same bytes.

- [x] T017 [P] [US3] Test in tests/core/test_ai_verbs.cpp and the same two window tests: unrelated lock, partly locked selection, Ask, no lock; one request, and its bytes differ from those without a lock only in the LOCKS list that is already sent today

## Phase 6: Polish

- [x] T018 Test through the real window in tests/gui/test_proof_e_gui.cpp: the person locks a track, presses Write in the AI verbs tab, and reads the lock's name; 0 requests, no sent record (SC-005)
- [ ] T019 Plants: take out each check in turn, see its test red, put it back, see it green; logs in the work folder (SC-004)
- [x] T020 Finish the table of sending routes in specs/4740-mg-4740-locks-before-send/contracts/locks-before-send.md from the code (FR-010)
- [x] T021 Merge integ/rolling, run the tests of the touched areas and the product guards, and renew the generated lists in a separate last commit

## Dependencies

T001, T002 first. US1, US2 and US3 need only T002. T006 and T011 change one file, one after the other. T018 to T021 come last.

## Parallel examples

After T002: T003, T009, T010, T015 and T016 touch different files.

## Implementation strategy

US1 alone already stops the largest loss (two paid requests without a song). US2 and US3 follow at once, because the function without US3's proof could refuse too much.

## Phase 7: Convergence

- [x] T022 Test in tests/gui/test_run_controls_stop_sends.cpp that a session whose region locks cannot be read sends no request (code `session.locked`) and that readable locks let it go on per FR-006 (partial)
- [ ] T023 Build and run the tests of the last question (`backlog.mg4740.ac01` to `ac07`, `lock_send_check`, `proof_e_flow`, the API route check) and rounds 6 and 7 of the plants, red and green, per SC-001, SC-003 and SC-004 (partial). Round 6 takes the last question alone away: the AI verbs (`5-4740-verb-last-check`), Vary, Regenerate and Revise (`6-4740-context-last-check`), the brief, Write and repair (`4-4740-sentence-last-check`), the plan request (`7-4740-plan-last-check`) and the session (`12-4740-session-lock`). Round 7 gives a repair the reason of a send before it, "Nothing was sent", although the Write was sent (`13-4740-repair-says-nothing-sent`)
