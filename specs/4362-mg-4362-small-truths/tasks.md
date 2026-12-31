# Tasks: Small messages and records say what happened

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/messages.md](contracts/messages.md), [quickstart.md](quickstart.md)

**Order**: per story, the test first and seen red. Offline; GUI tests offscreen. Stories are independent and may be split.

## What is left of this id

Joining the branch `feat/mg-4965-4362-ask-and-say` does **not** finish MG-4362. It holds the Models panel's Remove key (US3: T004, T005) and the check that shows why US5 is
struck (T016).

- Written on `feat/mg-4362-rest`, a later join: US2 (T002, T003), US6 (T008, T009), US8 (T012).
- US7 (T010, T011): on `feat/mg-4362-us7-locks`, on top of MG-4740, which changes the same messages; it joins after MG-4740.
- US3's other two places: MG-4823 and MG-4824.
- US1, US4: closed by the lead's ledger note of 2026-12-24; T013 and T014 only add the two header lines.
- US5: struck on 2026-12-25 (spec, Clarifications).
- An outside reader for both checklists (T017).

## Phase 1: Setup

T001 is answered (research R2): the attempt record is on the disk before each send.

## Phase 2: US2 - critique role (P1)

- [ ] T002 [US2] Red test `backlog.mg_4362.critique_spoke` in tests/cli/studio/critique/critique_check.cpp (mode `spoke`): dry run, used answer, thrown-away answer, failed call, record without the fields; planted: `spoke` always true, a thrown-away answer shown as used, an old record read as "no"
- [ ] T003 [US2] src/cli/studio/studio_critique.cpp: `spoke`, `used`, `why_not` in the output and record of a role critic; `role_answer` in list and show; the output schemas list them

## Phase 3: US3 - Remove key (P1)

- [ ] T004 [US3] Red tests in tests/gui/test_mg4362_panel_key_removal.cpp with a made-up key store: `failedDeleteSaysWhy`, `unreadableStoreSaysWhy`, `claimedDeleteIsNotBelieved`, `aDeletedKeyAsBefore`, `enterAndEscapeDeleteNothing`; planted: the swallowed error, the claimed delete
- [ ] T005 [US3] src/gui/panels.cpp `ModelManager::removeApiKey` shows the sentence of contracts/messages.md; register `backlog.mg_4362.*` in tests/qt/CMakeLists.txt

(The AI settings page and the local connection are MG-4823 and MG-4824.)

## Phase 4: US5 - struck

T006 and T007 are struck with US5.

- [ ] T016 [US5] tests/core_standalone/factory_drills_check.cpp: when the send starts, the attempt record is on the disk with state "sending" (beside "the first record write fails: nothing sent"); planted: the record written after the send

## Phase 5: US6 - replay settings (P2)

- [ ] T008 [US6] Red test `backlog.mg_4362.replay_names_setting` in tests/core_standalone/provider_ops_check.cpp: a replay that differs only in output limit, reasoning setting, grammar or cache mark, two at once, a setting with a tool result, output limit with another text, and a version-1 record; planted: a changed text hidden behind the output limit
- [ ] T009 [US6] src/ai/consent/audit.cpp `ReplayProvider::send`: prove the recorded settings by the stored fingerprint and name them; audit records stay as they are

## Phase 6: US7 - unreadable locks (P2)

- [ ] T010 [US7] Red test `backlog.mg_4362.unreadable_locks_no_unlock` in tests/gui/test_mg4362_unreadable_locks.cpp: messages 1 to 4 of contracts/messages.md word for word (5 can't be reached in the window today) and without "unlock"; nothing sent and nothing stored; removing the entry in the Region locks panel lets the request out; a readable lock keeps MG-4740's texts; planted: the old text in each of the four, the cause lost before the repair message
- [ ] T011 [US7] src/gui/composer_session.h and .cpp: `LockInTheWay {why, readable}` from `lockObstacleOf`, used by `StartingScore::refusal`; src/gui/ai_song_flow.h and .cpp: the other four messages choose by it, the check before a send keeps the cause

## Phase 7: US8 - MG-4077 window test (P3)

- [ ] T012 [US8] Test `backlog.mg_4362.song_changed_refusal_shown` in tests/gui/test_mg4362_song_changed_refusal.cpp: the question function changes the song and answers yes; the status line holds the refusal word for word; the question was called once; planted: a second question

## Phase 8: US1 and US4 - notes (P2, P3)

- [ ] T013 [P] [US1] One header line in include/midigenesis/orchestration/role_output_budget.h: "no caller in this version (MG-4362)"; the lead adds the MG-2980 ledger note
- [ ] T014 [P] [US4] One header line at include/midigenesis/qt/library.h:60: "called only by tests in this version (MG-4362)"; the lead adds the MG-105 ledger note

## Phase 9: Polish

- [ ] T015 Run the new tests, the tests of each touched folder, the CLI and studio suites, and `ctest --preset agent-ninja-product`; check that no text sent to an AI changed (request hash fixtures green)
- [ ] T017 Outside reader: checklists/requirements.md and checklists/messages.md

- [ ] T018 Hand over: `ws::lockInTheWayOfSend` (src/workspace/lock_send_check.cpp) gives the same "Unlock it" advice, also through MG-4883 in src/gui/mainwindow.cpp; the lead names an id

## Dependencies

T011 waits for MG-4740. Every other story stands alone.

## Strategy

US3 first (privacy), then US2, US6 and US8, then US7 when MG-4740 has joined.
