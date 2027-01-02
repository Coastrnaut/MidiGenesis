# Tasks: Claude Code can't go online before its consent

**Input**: [plan.md](plan.md), [spec.md](spec.md). A box is ticked only from a log or a reader's report (TICK-RULE).

**How it really went**: the 8 rows were added for rules that existed (commit ba09f477b6). They were not run red first and could not be: nothing was missing in the program. They passed afterwards in `C:/GIT/MidiGenesis-tmp/closeout/build-logs-small-s2/own-1.log`. This list was revised after that.

No setup and no foundation is needed: all tests and their registrations exist.

## Phase 1: User Story 1, no call without consent (P1)

**Goal**: show that the rule stands. **Independent test**: core.cli_send_guard and the two tests with the stand-in. Nothing is built.

- [ ] T001 [US1] A reader confirms that src/ai/cli_send_guard.cpp, `decideSend`, refuses first without a consent, and that tests/core_standalone/cli_send_guard_check.cpp asks for no consent, one taken back, another version and another model (FR-001)
- [ ] T002 [US1] Run test_claude_cli_studio_route (consentPerProjectVersionAndModel: refused and not started) and keep the log. Not in own-1.log (FR-001, scenarios 1 and 2)
- [ ] T003 [US1] Run test_cli_send_preview (nothingIsReadBeforeTheConsent: the stand-in is started 0 times; aConsentToAnotherTextAsksAgain: a consent to another text is refused) and keep the log. Not in own-1.log (FR-001, FR-003, scenarios 2 and 4)
- [ ] T004 [US1] Name the test of the batch: core.factory_run, "no consent: nothing sent" in tests/core_standalone/factory_run_check.cpp, green in own-1.log (FR-002, scenario 3)

## Phase 2: User Story 2, the addresses (P2)

**Goal**: each edge has its row. **Independent test**: test_netpolicy, endpointTable.

- [ ] T005 [US2] Eight rows in tests/qt/test_netpolicy.cpp, endpointTable_data (FR-004)

## Phase 3: Finish

- [ ] T006 Green log: own-1.log, test_netpolicy and core.cli_send_guard
- [ ] T007 Planted faults, only after the owner's yes, none run: closeout/plants-small/4672-no-172.patch and 4672-no-multicast.patch must turn rows of test_netpolicy red, 4672-no-consent.patch must turn core.cli_send_guard red (SC-003)
- [ ] T008 Name or write the test of scenario 5: with a consent and no chosen network mode the stand-in is started, in tests/qt/test_claude_cli_studio_route.cpp or tests/gui/test_cli_send_preview.cpp (found by the analyze step)
- [ ] T009 The usage reading in src/qt/cli_studio_route.cpp, `readUsage`, asks for the consent itself, right before the start (ruling 660, FR-005). Test first: noConsentStartsNothing in tests/qt/test_claude_cli_usage_reader.cpp and aConsentTakenBackBeforeTheReadingStartsNothing in tests/gui/test_cli_send_preview.cpp. Red: C:/GIT/MidiGenesis-tmp/closeout/build-logs-small-s2/mends-red-qt.log. Green: C:/GIT/MidiGenesis-tmp/closeout/build-logs-small-s2/mends-green.log

## Dependencies

T001 to T005 are independent of each other; T002, T003 and T006 need one build. T007 after them, T008 and T009 at any time.

## Checked against the code (implement step, 2027-01-01, tip 262f463aa4; no code changed, no box ticked)

- T001: present, src/ai/cli_send_guard.cpp:130-136; the test asks for all four cases (cli_send_guard_check.cpp:58-75). A reader decides.
- T002, T003: the tests exist as named; not run.
- T004: present, factory_run_check.cpp:850; the log names core.factory_run as passed.
- T005: present, tests/qt/test_netpolicy.cpp:74-78; commit ba09f477b6 adds only these lines. T006: the log names both tests as passed.
- T007 not run, T009 not decided (decided and built later, see below).
- T008: the test exists, tests/gui/test_local_only_stops_claude_code.cpp, othersWorkAsBefore (no stored mode, with a consent: started once); not in own-1.log, so its log is missing.
- The checklists were open on purpose when this step ran; the coordinating session asked for that order.

## Phase 4: Convergence

- [ ] T010 Ask for the batch's approval before every usage reading, per FR-001 (partial). Today a batch that waits for the usage to reset starts Claude Code for a reading again and again after the person took the approval back or after it ran out; it looks at the approval only when the limit is free (src/ai/factory/factory_run.cpp, waitForReset, `opt.usage()` before `readApproval`). The reading after a song (the same file, after the reply) doesn't ask either. No song is sent. Test: take the approval back during the wait, count 0 further readings, in tests/core_standalone/factory_reset_wait_check.cpp. Ruling 660: here. Built as `askUsage` in the same file, the only place that asks for a reading. Red: C:/GIT/MidiGenesis-tmp/closeout/build-logs-small-s2/mends-red.log, core.factory_reset_wait. Green: C:/GIT/MidiGenesis-tmp/closeout/build-logs-small-s2/mends-green-core.log
- [ ] T011 Planted faults for T009 and T010, only after the owner's yes, none run: closeout/plants-small/4672-batch-reads-without-asking.patch must turn core.factory_reset_wait red, 4672-reader-does-not-ask.patch must turn test_claude_cli_usage_reader and test_cli_send_preview red
- [ ] T012 One line in docs/cli/README.md, in the part about waiting for a usage reset, that the approval is checked before every reading, after the owner's yes (handover/small-s2-sentences.md)
- [ ] T014 Refuse a usage reading for which nobody set the question of consent (ruling 666, FR-005): `UsageConsent::refusal` in src/ai/cli_send_guard.cpp. Test first: noQuestionStartsNothing in tests/qt/test_claude_cli_usage_reader.cpp and the case "no question set" in tests/core_standalone/cli_send_guard_check.cpp. Red: C:/GIT/MidiGenesis-tmp/closeout/build-logs-small-s2/join-red.log. Green: C:/GIT/MidiGenesis-tmp/closeout/build-logs-small-s2/join-green.log
- [ ] T013 Six green runs of test_factory_ask with its slower practice clock. The runner looks at the clock once more for each reading, and the practice clock of this test moved one second per look, so planPilotRelease failed in 2 of 4 runs with factory.lock_held (C:/GIT/MidiGenesis-tmp/closeout/build-logs-small-s2/mends-green.log and mends-green-ask-2.log). The clock change is built; six of six runs are green: C:/GIT/MidiGenesis-tmp/closeout/build-logs-small-s2/rest3-result.log
