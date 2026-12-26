# Tasks: Small messages and records say what happened

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/messages.md](contracts/messages.md), [quickstart.md](quickstart.md)

**Order**: per story, the test first and seen red. Offline; GUI tests offscreen. Stories are independent and may be split.

## Phase 1: Setup

- [ ] T001 Read the factory send callers (src/orchestration/factory_cells.cpp and the batch runner that calls `appendEvent` with kind "send") and record in research.md R2 whether the line is written before the provider call; if it is not, report to the lead before T006 (SPENDING)

## Phase 2: US2 - critique role (P1)

- [ ] T002 [US2] Red test `studio.critique_role_spoke` in tests/cli: `--critic role --role R --dry-run` and a fallback give `spoke: false` and the line of contracts/messages.md; a mock call gives `spoke: true`; planted: today's record
- [ ] T003 [US2] src/cli/studio/studio_critique.cpp:272: `spoke` from `report.provenance.calls >= 1`; the line; the output schema lists `spoke`

## Phase 3: US3 - Remove key (P1)

- [ ] T004 [US3] Red tests in tests/gui/test_mg4362_panel_key_removal.cpp with a made-up key store: `failedDeleteSaysWhy`, `unreadableStoreSaysWhy`, `claimedDeleteIsNotBelieved`, `aDeletedKeyAsBefore`, `enterAndEscapeDeleteNothing`; planted: the swallowed error, the claimed delete
- [ ] T005 [US3] src/gui/panels.cpp `ModelManager::removeApiKey` shows the sentence of contracts/messages.md; register `backlog.mg_4362.*` in tests/qt/CMakeLists.txt

(The AI settings page and the local connection are MG-4823 and MG-4824.)

## Phase 4: US5 - durable 'send' line (P1, SPENDING)

- [ ] T006 [US5] Red test `orchestration.factory_send_line_durable` in tests/orchestration with a flush seam that fails: `factory.record_not_durable`, nothing sent (the fake provider counts 0 calls); planted: flush only
- [ ] T007 [US5] src/orchestration/factory_record.cpp:515-519: OS flush through the existing platform seam after `out.flush()`; failure returns `factory.record_not_durable`

## Phase 5: US6 - replay settings (P2)

- [ ] T008 [US6] Red test `ai.replay_names_setting` in tests/ai: records differing only in max_tokens, reasoning, grammar, cache mark (each, and two at once); an old record without `settings` gives the long list; planted: today's message
- [ ] T009 [US6] src/ai/consent/audit.cpp: write `settings` in new records (:152), read it (:288), compare before :525 and name each that differs; the request hash unchanged

## Phase 6: US7 - unreadable locks (P2)

- [ ] T010 [US7] Red test `gui.unreadable_locks_no_unlock` in tests/gui: a song with malformed region locks; approve gives the US7 message; planted: "unlock it"
- [ ] T011 [US7] src/gui/composer_session.cpp:318-324 tells `region:malformed` apart; src/gui/ai_song_flow.cpp:461-464 and :192 use its own text

## Phase 7: US8 - MG-4077 window test (P3)

- [ ] T012 [US8] Test `gui.song_changed_refusal_shown` in tests/gui: the question function changes the song and answers yes; the status line holds the refusal word for word; the question was called once; planted: a second question

## Phase 8: US1 and US4 - notes (P2, P3)

- [ ] T013 [P] [US1] One header line in include/midigenesis/orchestration/role_output_budget.h: "no caller in this version (MG-4362)"; the lead adds the MG-2980 ledger note
- [ ] T014 [P] [US4] One header line at include/midigenesis/qt/library.h:60: "called only by tests in this version (MG-4362)"; the lead adds the MG-105 ledger note

## Phase 9: Polish

- [ ] T015 Run the new tests, the tests of each touched folder, the CLI and studio suites, and `ctest --preset agent-ninja-product`; check that no text sent to an AI changed (request hash fixtures green)

## Dependencies

T001 before T006-T007. Every other story stands alone.

## Strategy

P1 first (US2, US3, US5), then US6, US7, then US8 and the notes.
