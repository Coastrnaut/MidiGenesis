# Tasks: a lowered limit holds at once (MG-4354)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/limits-at-once.md, quickstart.md in this folder

**Prerequisites**: plan.md, spec.md

**Tests**: requested; written first and red for the right reason on today's code.

**Organization**: by user story. A box is ticked only from a build and a log.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 Look whether MG-4316 is already merged. If it is, use its window count and leave out T006 and the first half of T013; say so in the commit message (spec.md, Neighbours)
- [ ] T002 New test program tests/gui/test_mg4354_limits_at_once.cpp with tests/support/studio_accounts.h, registered in tests/qt/CMakeLists.txt like backlog.mg_4280: a stand-in that counts requests and shows for each its cache mark, timeout, effort and output limit

## Phase 2: Foundational

- [ ] T003 include/midigenesis/ai/budget.h, src/ai/keys/budget.cpp: a source of limits, asked at the start of each send and again after a wait; without a source as today. "for each the stricter of all places where it is set; 0 = none; a lost limit refuses" (FR-001, FR-004)
- [ ] T004 include/midigenesis/ai/budget.h, src/ai/keys/budget.cpp: book into a count that is shared with its owner: look and reserve under a short lock, send without it, settle under it (FR-006, research R2); a core test with two providers on one count and a limit of 1: exactly one send
- [ ] T005 include/midigenesis/qt/provider_factory.h, src/qt/provider_factory.cpp: hand source and count through the chain options
- [ ] T006 src/gui/mainwindow.h, src/gui/mainwindow.cpp: one function that reads all limits for a way (parameters page, Models panel, Provider studio) and the counts of the Create page and of the AI verbs, each for Claude and the local model

## Phase 3: User Story 1 - A lowered limit stops the next request (P1)

**Goal**: 0 further requests on each of the four ways.

**Independent Test**: test_mg4354_limits_at_once.

- [ ] T007 [US1] tests/gui/test_mg4354_limits_at_once.cpp: `loweredRequestLimitHoldsAtOnce`, `loweredTokenLimitHoldsAtOnce`, `limitLoweredWhileASongIsMade`, `raisedLimitSendsAgain`, `aiVerbFollowsTheLoweredLimit`, and the first again for Compose and for the composer's session; each reads the message too (FR-001 to FR-003)
- [ ] T008 [US1] tests/gui/test_mg4354_limits_at_once.cpp: `raisedOutputLimitWaitsForTheNextSong`, `changedLimitAsksNoConsent`, `stricterOfTwoRequestLimitsHolds` (FR-003a, FR-003b, FR-004)
- [ ] T009 [US1] src/qt/provider_factory.cpp: with a source the consent check gets no request limit and no output limit of its own; the budget layer checks both (src/ai/keys/budget.cpp); the check of the grant and of a withdrawn consent unchanged (FR-005); tests/qt/test_consent_gate.cpp stays green without a source
- [ ] T010 [US1] src/gui/ai_connection.cpp: source and count for the Create page and the AI verbs
- [ ] T011 [US1] src/gui/mainwindow.cpp: source for Compose (both ways) and the composer's session; the request check of its own in `composeWithProvider` goes, the check of a withdrawn consent stays
- [ ] T012 [US1] src/gui/mainwindow.cpp, src/gui/ai_connection.cpp: the sentence for a lowered output limit, contracts/limits-at-once.md row 3

## Phase 4: User Story 2 - Changing a setting does not give the requests back (P1)

**Goal**: at most N requests for a limit of N.

**Independent Test**: the cases below.

- [ ] T013 [US2] tests/gui/test_mg4354_limits_at_once.cpp: `changedPriceKeepsTheCount`, `changedCacheKeepsTheCount`, `unknownCostSurvivesTheChange`, `claudeCountSurvivesTheLocalModel` (FR-006)
- [ ] T014 [US2] src/gui/ai_connection.cpp: `configurationChanged` and a replaced connection leave the count alone; a request of the old connection that ends later is booked in the same count

## Phase 5: User Story 3 - The cost table shows the limit that holds (P2)

**Goal**: limit, booked, left.

**Independent Test**: test_cost_token_panel, test_mg4354_limits_at_once.

- [ ] T015 [US3] tests/gui/test_cost_token_panel.cpp and tests/gui/test_mg4354_limits_at_once.cpp: `tableShowsTheLimitAndWhatIsLeft`, `unknownCostReadsAtMost`, `openTableFollowsAChangedLimit`, `olderPeriodSaysNotRecorded`, `recordHoldsNoLimit` (FR-009 to FR-012)
- [ ] T016 [US3] src/gui/cost_token_panel.h, src/gui/cost_token_panel.cpp, src/gui/studio_shell.cpp: the panel asks for the limits that hold now, adds the row for all tokens, shows the sentence that each page counts for itself, and reads again when a setting was stored. "left = limit - booked, never below 0"

## Phase 6: User Story 4 - The cache switch and the other parameters (P2)

**Goal**: the next request has no cache mark.

**Independent Test**: test_mg4354_limits_at_once.

- [ ] T017 [US4] tests/gui/test_mg4354_limits_at_once.cpp: `cacheOffHoldsForTheNextRequest`, `timeoutAndEffortHoldForTheNextSong`; the sent text is compared byte for byte (FR-007)
- [ ] T018 [US4] src/gui/ai_connection.cpp, src/qt/provider_factory.cpp: cache mark read per request; timeout, effort and pinned model in the comparison of the kept connection

## Phase 7: User Story 5 - A new context length says what it does (P2)

**Goal**: no limit changes without a word.

**Independent Test**: test_provider_parameters, test_provider_parameters_panel.

- [ ] T019 [US5] tests/qt/test_provider_parameters.cpp and tests/gui/test_provider_parameters_panel.cpp: `contextRefusedForAChosenLimit`, `automaticLimitIsNamed`, `applyLeavesTheOtherLimits`, `appliedOnlyWhenStored`; tests/gui/test_mg4354_limits_at_once.cpp: `connectingNamesTheChangedLimits` (FR-008, FR-013 to FR-016)
- [ ] T020 [US5] include/midigenesis/qt/provider_parameters.h, src/qt/provider_parameters.cpp: the refusal; the list of changed limits (name, old, new) in the result of applying and of connecting
- [ ] T021 [US5] src/gui/provider_parameters_panel.cpp, src/qt/claude_connect_service.cpp, src/gui/ai_connection.cpp, src/gui/ai_settings_page.cpp: the messages of contracts/limits-at-once.md

## Phase 8: Polish

- [ ] T022 [P] docs/guides/ai-composer.md: from when a limit holds, that the count goes on, what the table shows (FR-010)
- [ ] T023 Planted faults of the table in spec.md, one build each, each turns exactly its test red; written down in the commit message of the tests
- [ ] T024 Run quickstart.md, steps 1 and 2

## Dependencies

T003 to T006 first. Stories 1 and 2 belong in one merge: story 1 alone would leave the count starting again. Stories 3, 4 and 5 are independent of each other; story 5 touches other files and can be
built beside the rest. The first useful part is stories 1 and 2.
