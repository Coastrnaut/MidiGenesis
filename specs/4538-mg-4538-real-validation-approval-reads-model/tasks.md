# Tasks: MG-4538 A paid production run needs a paid approval for the model it uses

**Input**: spec.md, plan.md, research.md, contracts/approval-question.md
**Tests**: requested (FR-009); stand-ins and invented records only. Never a real run.

## Phase 1: Setup

- [x] T001 List the options and the provider each command reads, in specs/4538-mg-4538-real-validation-approval-reads-model/research.md

## Phase 2: User Story 1 - no paid run on a free approval (P1)

- [x] T002 (judge-4538-join.md; p14-test.log) [US1] Tests productionNeedsAPaidRecordForItsModel and productionCapIsNeverAboveTheRecord in tests/qt/test_real_validation_authz.cpp (FR-001, FR-002, FR-004)
- [x] T003 (judge-4538-join.md; p14-test.log) [US1] Ask for the provider and model the command reads, and name the local model, in tests/tools/real_validation.cpp (FR-001, FR-002, FR-004, FR-008)

## Phase 3: User Story 2 - denied means nothing is sent (P1)

- [x] T004 (judge-4538-join.md; p14-test.log) [US2] Tests deniedStopsProductionAndConnect and connectCountsAsClaude in tests/qt/test_real_validation_authz.cpp (FR-003, FR-005)
- [x] T005 (judge-4538-join.md; p14-test.log) [US2] Use the same answer for consent and for connect in tests/tools/real_validation.cpp (FR-003, FR-005)

## Phase 4: User Story 3 - unread options (P1)

- [x] T006 (judge-4538-join.md; p14-test.log) [US3] Test unreadOptionsCannotSwitchTheCheckOff in tests/qt/test_real_validation_authz.cpp (FR-007, FR-008)
- [x] T007 (judge-4538-join.md; p14-test.log) [US3] Take the unread common names out of each command's options in tests/tools/real_validation.cpp (FR-007)

## Phase 5: User Story 4 - giving up a held request (P2)

- [x] T008 (judge-4538-join.md; p14-test.log) [US4] Extend heldRequestIsNeverResentAndCanBeAbandoned in tests/qt/test_real_song_production.cpp (FR-006)
- [x] T009 (judge-4538-join.md; p14-test.log) [US4] Decide a given-up request before the preflight and the lanes in tests/tools/real_validation.cpp (FR-006)

## Phase 6: the later decisions (P1)

- [x] T013 (judge-4538-join.md; p14-test.log) [US3] Tests sharedOptionsPerCommand, mockOnlyOptionsNeedMock and the counted connections in unreadOptionsCannotSwitchTheCheckOff in tests/qt/test_real_validation_authz.cpp (FR-010, FR-012)
- [x] T014 (judge-4538-join.md; p14-test.log) [US3] One option list per command, and the mock-only refusal, in tests/tools/real_validation.cpp (FR-010, FR-012)
- [x] T015 (judge-4538-join.md; p14-test.log) [US3] Test resolveAsksByItsChoice in tests/qt/test_real_validation_authz.cpp, and the check by --choice in tests/tools/real_validation.cpp (FR-011)
- [x] T016 (judge-4538-join.md; p14-test.log) [US3] Test mockRunStartsOnlyTheStandIn in tests/qt/test_real_validation_cli.cpp; the mark in tests/tools/cli_bridge/claude_stand_in.h, both stand-ins and the check in tests/tools/real_validation.cpp (FR-013)
- [x] T017 (judge-4538-join.md; p14-test.log) [US5] Tests noFittingApprovalNothingIsReadOrSent and anotherSnapshotIsNotTheApprovedModel in tests/qt/test_provider_smoke.cpp, the check in tests/tools/provider_smoke_lib.cpp, docs/guides/ai-composer.md (FR-014)

- [x] T018 (judge-4538-join.md; p14-test.log) [US5] Test anApprovalIsGoodForOneStart in tests/qt/test_provider_smoke.cpp and the marker in tests/tools/provider_smoke_lib.cpp (FR-015)
- [x] T019 (judge-4538-join.md; p14-run.log, 17 of 17 rows) [US1] Test everyCommandAsksAndNoDryRunSends in tests/qt/test_real_validation_authz.cpp (FR-016)

- [x] T021 (judge-4538-join.md; p14-test.log) [US3] Test switchesTakeYesOrNoOnly in tests/qt/test_real_validation_authz.cpp and the yes-or-no check in tests/tools/real_validation.cpp (FR-007)
- [x] T022 (judge-4538-join.md; p14-test.log) [US1] Test everyCommandOfTheProgramIsKnownHere in tests/qt/test_real_validation_authz.cpp and the list of commands that contact nobody in tests/tools/real_validation.cpp (FR-016)

- [x] T023 (judge-4538-join.md; p14-test.log) [US3] Every command and every spelling: switchesTakeYesOrNoOnly (seven commands), cliRunRefusesAMisspelledSwitch in tests/qt/test_real_validation_cli.cpp (--cli-program), thePracticeOptionsOfTheOtherToolAreRefused in tests/qt/test_provider_smoke.cpp; the check of --variant in tests/tools/real_validation.cpp (FR-007, FR-017)
- [x] T025 (judge-4538-join.md; p14-test.log) [US3] Test theCountingKeyStoreIsTheOneThatIsRead in tests/qt/test_real_validation_authz.cpp and the one place each for the key store and the key file in tests/tools/real_validation.cpp (FR-017)
- [x] T026 (judge-4538-join.md; p14-test.log) [US3] Own words of consent, finish-offline, album, ack, billable, a4 and acknowledge-duplicate-charge: rows in switchesTakeYesOrNoOnly and the check in tests/tools/real_validation.cpp (FR-007, FR-017)
- [x] T027 (judge-4538-join.md; p14-test.log) [US3] Tests aNumberThatCannotBeReadIsRefused and aMissingValueNeverHidesTheNextOption in tests/qt/test_real_validation_authz.cpp and the checks in tests/tools/real_validation.cpp (FR-019)
- [x] T028 (judge-4538-join.md; p14-test.log) [US3] Test practiceAndRealRunsNeverShareAFolder in tests/qt/test_real_validation_authz.cpp, the practice marks and the check in tests/tools/real_validation.cpp (FR-020)
- [x] T029 (judge-4538-join.md; p14-test.log) [US3] Test aSecondSongNeverDeletesTheFirst in tests/qt/test_real_validation_authz.cpp and the run's mark in tests/tools/real_validation.cpp (FR-021)
- [x] T030 (judge-4538-join.md; p14-test.log) [US1] The record's id in the results: aSecondSongNeverDeletesTheFirst and test_provider_smoke, tests/tools/real_validation.cpp, tests/tools/provider_smoke_lib.cpp (FR-022)
- [x] T031 (judge-4538-join.md; p14-test.log) [US3] Test theBarrierStopsARunWithoutStandIns in tests/qt/test_real_validation_authz.cpp and the barrier for test programs in tests/tools/real_validation.cpp: no planted fault rests on the approval check alone (FR-009)
- [x] T024 (judge-4538-join.md: the rule stands in the contract, tick it with T020; T020 ticked from gate 10, MG-1807 run 20261227T200616Z at 69ac74aed6) The rule of FR-018 stands in contracts/approval-question.md; MG-4538 is not recorded while T023 to T030 and T031 are open, T020 with the gate log (FR-018)

## Phase 7: Proof

Only test_real_validation_connect covers the parts below, and it runs only in the gate, because it writes invented keys to the Windows
credential store. T020 is ticked with the gate log, not before.

- [x] T020 (gate 10, MG-1807 run 20261227T200616Z at 69ac74aed6: test_real_validation_connect passed) Gate log of test_real_validation_connect is green on this change: `connect` past the approval check with stand-ins (T004), the
  key ring options of `connect`, `bench` and `aisong` in the new option lists (T014), and `--preflight yes` stopping before any request (T019's
  table)

- [x] T011 (judge-4538-join.md; pl4538-run.log, 32 of 32) Thirty-two planted faults, each red in the one test function named for it and then green again: pl4538-provider (T002), pl4538-model (T002), pl4538-cap (T002), pl4538-consent (T004), pl4538-connect (T004), pl4538-options (T006), pl4538-giveup (T008), pl4538-resolve (T015), pl4538-mockonly (T013), pl4538-standin (T016), pl4538-smoke (T017), pl4538-smokeused (T018), pl4538-smokevalue (T021), pl4538-dryrun (T019), pl4538-askfullsong (T019), pl4538-word (T021), pl4538-newcommand (T022), pl4538-nobody (T022), pl4538-variant (T023), pl4538-keyread (T025), pl4538-finishempty (T026), pl4538-billable (T026), pl4538-consentword (T026), pl4538-album (T026), pl4538-number (T027), pl4538-swallow (T027), pl4538-anyoption (T027), pl4538-mixedpractice (T028), pl4538-mixedreal (T028), pl4538-songdelete (T029), pl4538-songsettings (T029), pl4538-approvaltext (T030); patches and logs in C:/GIT/MidiGenesis-tmp/slot4-next/
- [x] T012 (gate 10, MG-1807 run 20261227T200616Z at 69ac74aed6: the seven suites of quickstart.md step 2 and the product guards passed, 5175 of 5175) The suites of quickstart.md and the product guards

## Dependencies

T003 before T005 and T009; the tests of a story before its change. T010 is dropped (ruling 372: no older program is compiled or started). US1 alone is the smallest useful part.
