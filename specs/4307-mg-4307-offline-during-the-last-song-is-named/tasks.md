# Tasks: Offline chosen during the last song of a batch is named as the reason (MG-4307)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/endings.md, quickstart.md in this folder

**Prerequisites**: plan.md, spec.md

**Tests**: requested; written first and red for the right reason on today's code (the test of `s5a` is green on today's code and red with its planted fault).

**Organization**: by user story. A box is ticked only from a build and a log.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 Look whether MG-4409, MG-4354 or MG-4316 has changed src/ai/factory/factory_run.cpp or src/ai/keys/budget.cpp in the meantime, and place the changes beside theirs

## Phase 2: User Story 1 - The last song ends with the true reason (P1)

**Goal**: the network mode is named after every song.

**Independent Test**: test_factory_ask, core.factory_run.

- [ ] T002 [US1] tests/gui/test_factory_ask.cpp, beside `offlinePausesResumeGoesOn`: `lastSongNamesOffline`, `lastSongNamesLocalOnly`, `lastPilotSongNamesOffline`, `nothingLeftIsSaid`, `resumeAfterTheLastSongSendsNothing`, `missingReadingStaysUnsettled` (FR-001, FR-002, FR-004, FR-005)
- [ ] T003 [US1] tests/core_standalone/factory_run_check.cpp: `unsettledStaysUnsettled` (record and event), `stoppedLastSongPromisesNoSong`, two last songs at the same time, a rerun of one song, a last song that is held, a stronger ending that stays (FR-002, FR-003, FR-005; the table of data-model.md)
- [ ] T004 [US1] src/ai/factory/factory_run.cpp: the mode is asked after every unsettled song when no other ending is set; texts B and D of contracts/endings.md when no song is left

## Phase 3: User Story 2 - A wait that Offline ends says so (P2)

**Goal**: the reason of the ended wait.

**Independent Test**: test_studio_chain_live_network, the budget checks.

- [ ] T005 [US2] tests/core_standalone/provider_budget_check.cpp: `localOnlyDuringThePaceWait`, `cancelDuringTheWaitStaysCancelled`, both with a clock of the test (FR-006)
- [ ] T006 [US2] tests/gui/test_studio_chain_live_network.cpp, beside `retryRefusedAfterOffline`: `offlineDuringTheRetryWait` (1 request at the server), `studioStillRepeatsNothing` (FR-006, FR-007)
- [ ] T007 [US2] include/midigenesis/ai/budget.h, src/ai/keys/budget.cpp: the optional question about the network mode, asked when a wait ends by a cancel; texts W1 and W2; without the question today's answer
- [ ] T008 [US2] src/qt/provider_factory.cpp: the question is answered from the chain's source of current settings, for the address of the chain

## Phase 4: User Story 3 - The open test of the critique (P2)

**Goal**: the gap that MG-4227 wrote down is closed.

**Independent Test**: cli.studio_critique_s5a_loopback.

- [ ] T009 [P] [US3] tests/cli/studio/critique/critique_s5a_ws_check.cpp: `s5aStoppedByOffline`, after the pattern of case 8 in tests/cli/studio/critique/critique_local_ws_check.cpp (FR-008)
- [ ] T010 [P] [US3] tests/cli/factory/test_factory_auto_usage.cpp:212 is read and left as it is: rows none, offline, local (FR-008)

## Phase 5: Polish

- [ ] T011 [P] docs/guides/ai-composer.md: the sentence of contracts/endings.md
- [ ] T012 Planted faults of the table in spec.md, one build each, each turns exactly its test red; written down in the commit message of the tests
- [ ] T013 Run quickstart.md, steps 1 to 3

## Dependencies

Stories 1, 2 and 3 are independent of each other. In each the tests come before the code. The first useful part is story 1.
