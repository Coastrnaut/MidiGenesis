# Tasks: Stop batch says whether the provider really stopped it (MG-4316)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/stop-answers.md, quickstart.md in this folder

**Prerequisites**: plan.md, spec.md

**Tests**: requested; written first and red for the right reason on today's code.

**Organization**: by user story. A box is ticked only from a build and a log.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 Look whether MG-4354 is already merged. If not, build the count that goes on as its plan describes (specs/4354-mg-4354-changed-limits-reach-the-running-connection/research.md, R2) and tell the lead, so that MG-4354 does not build it again

## Phase 2: Foundational

- [ ] T002 include/midigenesis/ai/batch_send.h: the answer of a stop (`accepted` | `refused` | `not_sent` | `unknown`, and a reason in words) as the result of `BatchRoute::cancel`; "a stop was begun" in `BatchResultsReply`; the test routes in tests/core_standalone/batch_send_cases.h (two) and tests/gui/test_batch_resume.cpp adapted
- [ ] T003 include/midigenesis/ai/batch_send.h, src/ai/provider/batch_send.cpp: the record's field `stop_accepted`, "only in state `submitted`, after an accepted stop; removed when the batch is closed. Another form makes the record invalid"; a record without it keeps its bytes (tests/core_standalone/batch_route_check.cpp)

## Phase 3: User Story 1 - "Stopped" is only said when it is true (P1)

**Goal**: page, record and provider agree.

**Independent Test**: test_batch_stop.

- [ ] T004 [US1] tests/gui/test_batch_stop.cpp: `refusedStopIsNotStopped`, `unreachableStopIsNotStopped` (closed connection; Offline chosen: nothing reaches the server), `timedOutStopSaysNotKnown`, `acceptedStopStaysOpen` (also after a restart), `answersAfterTheStopAreKept`, `endedBeforeTheStopIsFinished`, `lateStopIsFoundInTheResults`, `noBatchIsSentAgain`; `stopCancelsQueued` and `stopKeepsAnswered` unchanged and green (FR-001 to FR-007, FR-012)
- [ ] T005 [US1] tests/core_standalone/batch_route_check.cpp: the table of data-model.md on the sender; the present case "cancelled batch" (a cancel whose results are not finished) now expects an open batch and no booking, named in the commit message
- [ ] T006 [US1] include/midigenesis/qt/claude_batch.h, src/qt/claude_batch.cpp: the cancel returns its answer by the rule that submitting uses; the results reply says whether a stop was begun; tests/qt/test_claude_batch_route.cpp
- [ ] T007 [US1] src/ai/provider/batch_send.cpp: `cancel` asks for the state once after every stop and closes only an ended batch; results that do not match leave it open; the record is saved before the answer is given
- [ ] T008 [US1] src/gui/provider_studio.cpp: the sentences of contracts/stop-answers.md, also in the page's state line

## Phase 4: User Story 2 - The stop goes to the account that started the batch (P1)

**Goal**: 0 requests with another account's key.

**Independent Test**: test_mg4286_every_page_account.

- [ ] T009 [US2] tests/gui/test_mg4286_every_page_account.cpp: `stopUsesTheStartingAccount`, `resultsUseTheStartingAccount`, `startingAccountSurvivesARestart`, `goneAccountContactsNobody`, `unknownAccountIsNamed`, `songFolderHoldsNoAccount`; two open batches of two accounts in one press; `batchResultsRefused` stays green (FR-008 to FR-011)
- [ ] T010 [US2] include/midigenesis/qt/providersettings.h, src/qt/providersettings.cpp: record key and account name of open batches, "At most 200 entries; the oldest leaves first"
- [ ] T011 [US2] src/gui/panels.h, src/gui/panels.cpp: a key source for a named account that does not change the choice, and why it cannot be used
- [ ] T012 [US2] src/gui/provider_studio.cpp: the account is written before the batch is sent ("If it cannot be written, the batch is not sent"), one configuration per batch for Stop and Get results, the entry removed when the batch is closed, refused or uncertain

## Phase 5: User Story 3 - A refusal names its reason (P2)

**Goal**: the true reason and what helps.

**Independent Test**: test_mg4280_compose_limits, test_budget.

- [ ] T013 [US3] tests/gui/test_mg4280_compose_limits.cpp: `earlierUnknownPriceIsNamed`, `missingPriceIsNamed`; tests/gui/test_ai_connection_e2e.cpp: the first again on the Create page (FR-013)
- [ ] T014 [US3] (2026-12-31: main says both reasons since MG-4735, no code here; the codes below are not built) include/midigenesis/ai/budget.h, src/ai/keys/budget.cpp: `budget.cost_unknown_earlier` and `budget.cost_unknown`; the expected codes in tests/unit/test_budget.cpp and tests/r6/spend_safety/price_missing_admission_check.cpp looked at one by one (research R7)
- [ ] T015 [US3] (2026-12-31: as T014) src/gui/mainwindow.cpp (`noteBudgetStop`), src/gui/ai_song_flow.cpp: the sentences

## Phase 6: User Story 4 - Changing a setting does not start the count again (P2)

**Goal**: at most N requests for a limit of N.

**Independent Test**: the case below.

- [ ] T016 [US4] tests/gui/test_ai_connection_e2e.cpp: `changedLimitKeepsTheCountOnCreate` (FR-014)

## Phase 7: Polish

- [ ] T017 [P] docs/guides/ai-composer.md: two sentences where the test batch is named: what Stop can and cannot do, and which account it uses
- [ ] T018 [P] specs/3847-mg-3847-provider-batch-stop-button/amendments/001.md: which sentences of FR-002 and FR-003 this feature replaces; the comment above `stopBatches` in src/gui/provider_studio.cpp likewise
- [ ] T019 Planted faults of the table in spec.md, one build each, each turns exactly its test red; written down in the commit message of the tests
- [ ] T020 Run quickstart.md, steps 1 to 3

## Dependencies

T002 and T003 first. Stories 1 and 2 touch the same functions of the page: one after the other. Stories 3 and 4 are independent of them. The first useful part is story 1.
