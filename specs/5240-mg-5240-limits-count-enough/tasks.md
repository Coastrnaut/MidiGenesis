# Tasks: Cost limits count enough

**Input**: Design documents from `specs/5240-mg-5240-limits-count-enough/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cost-decision.md, quickstart.md

**Tests**: asked for in the spec (SC-001 to SC-007). They come first, in a commit of their own that builds on the code before the change. Only stand-ins answer: no
provider, no key store, no paid test client.

**Boxes**: a box is ticked only when a build or test log, or an outside reader's report, proves the task (TICK-RULE.md); the source is named beside it.

## Phase 1: Setup

- [ ] T001 After the lead's word that `feat/mg-4843-4802-gate10` is fixed: merge it into `feat/mg-5240-limits-count-enough`, read the four places of FR-001 again in `src/ai/keys/budget.cpp`, `src/ai/api_verb_route.cpp`, `src/ai/keys/key_ring.cpp` and `src/ai/keys/spend_record.cpp`, and correct the "Design" table in `specs/5240-mg-5240-limits-count-enough/plan.md` when a place has moved. No code before this

## Phase 2: Foundational

- [ ] T002 Add the field `answerTokens` (last field, `std::int64_t`, default 0, "in memory only: not sent, not hashed, not logged, not stored") to `ChatTurn` in `include/midigenesis/ai/provider.h`, unused, so that the tests build
- [ ] T003 Register the new Qt-free program `cost_counts_enough_check` as `core.mg5240_endings`, `core.mg5240_limits` and `core.mg5240_estimate` in `tests/core/CMakeLists.txt`, and the new studio test `test_mg5240_failed_request_counts` in `tests/qt/CMakeLists.txt`

## Phase 3: User Story 1 - A failed paid request counts in every limit (Priority: P1)

**Goal**: one decision for an ending without usage, in the window limit, the verb limit, the key limit and the cost record.

**Independent Test**: `core.mg5240_endings`, `core.mg5240_limits`, the new cases of `core.r6_multikey_failure_costs` and `core.api_verb_route`, and `test_mg5240_failed_request_counts`.

### Tests for User Story 1

- [ ] T004 [US1] Write the case `endings` in `tests/core_standalone/cost_counts_enough_check.cpp`: every row of FR-002 for the statuses 400, 401, 402, 403, 404, 408, 409, 413, 422, 429, 499, 500, 502, 503, 504, 520 and 529, a rate and a spend error with a status of 500, a timed-out and an overloaded error with 400 (the worst case wins), an error without a status, lost, cancelled, unreadable and cut off, and stopped before sending. For each, compare the window limit, the key limit and the cost record with one table written in the test (SC-001); reported usage with an error is booked (FR-003); the `errored` item of a batch stays 0
- [ ] T005 [US1] Write the case `limits` in `tests/core_standalone/cost_counts_enough_check.cpp`: a cost limit with room for one worst case; after a 529 the next request is refused before sending, after a 429 it is sent (SC-002); the token limits count the worst case too; the number of requests sent with 429, 500 and 529 stays that of today (FR-011)
- [ ] T006 [P] [US1] Add the statuses 499, 408 and 500 with refusal kinds to the table in `tests/ai/multikey/multikey_check.cpp`, and a spend refusal with status 500 that stores no confirmed carry-over
- [ ] T007 [P] [US1] Add to `tests/ai/budget/api_verb_route_check.cpp`: a rate and a billing error without a status inside a started answer keep the worst case in the journal; the same with 429 and 402 book 0; the key ring's own refusal before sending books 0; the words and the stop after a spend error are those of today (FR-012)
- [ ] T008 [P] [US1] Write `tests/gui/test_mg5240_failed_request_counts.cpp`: the studio window offscreen with a stand-in service that answers 529, a cost limit with room for one request; the second request isn't sent, the window shows today's sentence for the reached limit, and the stand-in has seen one request. The same with 429: two requests

### Implementation for User Story 1

- [ ] T009 [US1] In `keyRingCostWithoutUsage` in `src/ai/keys/key_ring.cpp`, let a refusal and a spend refusal be `Release` only with a status from 400 to 499 that is neither 408 nor 499; update the comment in `include/midigenesis/ai/key_ring.h`
- [ ] T010 [US1] In `BudgetedProvider::recordResult` in `src/ai/keys/budget.cpp`, ask the shared rule in place of `httpStatus >= 400`; the two reasons in contracts/cost-decision.md stay word for word
- [ ] T011 [US1] In `settleFor` in `src/ai/api_verb_route.cpp`, give `RateLimited`, `SpendRefused` and `NotSent` only when the shared rule or `failedBeforeSending` says 0, otherwise `Uncertain`; choose the outcome text and the stop after a spend error by the failure's kind
- [ ] T012 [P] [US1] Name the page that says that errored requests of a batch aren't billed in the comment at the 0 branch of `BatchSender::book` in `src/ai/provider/batch_send.cpp`; no change of behaviour

## Phase 4: User Story 2 - A usage without counts is not a free answer (Priority: P2)

**Goal**: a compatible answer without real counts keeps the worst case; a local server stays without cost.

**Independent Test**: the new cases of `test_local_compatible`.

### Tests for User Story 2

- [ ] T013 [US2] Add to `tests/qt/test_local_compatible.cpp`: each broken usage of FR-004 (no input count, no output count, empty object, only the total, input 0, negative, fraction, text, null) from a stand-in on this computer whose model has a price in the test's table (the price makes it cost; the reading of the usage is the same for every address); the answer's text is kept, the usage isn't given, the window limit and the song's record keep the worst case (SC-003). Good counts and output 0 are booked as today
- [ ] T014 [US2] Add to `tests/qt/test_local_compatible.cpp`: a broken reasoning breakdown leaves the usage given and the breakdown not given (FR-005); a local server without a price adds no known cost with a usage without counts and with status 500, and the next request goes out (FR-006)

### Implementation for User Story 2

- [ ] T015 [US2] In `OpenAiCompatibleProvider::send` in `src/qt/llm.cpp`, set `reported` only when "the input count is a whole number of 1 or more and the output count one of 0 or more"; read the reasoning breakdown only as a whole number of 0 or more

## Phase 5: User Story 3 - The estimate holds the returned thinking (Priority: P3)

**Goal**: the estimate of a step is never below what its returned answers are billed.

**Independent Test**: `core.mg5240_estimate` and the new case of `test_api_thinking_roundtrip`.

### Tests for User Story 3

- [ ] T016 [US3] Write the case `estimate` in `tests/core_standalone/cost_counts_enough_check.cpp` (FR-007, FR-008): answers with empty thinking text that reported 100, 20,000 and 60,000 output tokens (SC-004, the sum computed in the test); a long signature with a small reported number (the bytes count); hidden thinking of an unknown block type; two earlier answers, both counted; an answer without usage counts the request's output limit; requests without returned thinking, with tool calls, tool results and a schema, give the numbers written in the test, taken from the code before the change (SC-005)
- [ ] T017 [US3] Add to the same case a tool loop with a stand-in model and a cost limit with room for the next step only without the thinking: the step is refused before sending and the staged notes are kept; the reserve of the song's record, the cost record's worst case and the window limit agree (FR-009)
- [ ] T018 [P] [US3] Add to `tests/qt/test_api_thinking_roundtrip.cpp`: the second step's body, its request fingerprint and the audit record are the same with and without `answerTokens` (FR-010, SC-007), and the estimate of the second step isn't below the first answer's output tokens

### Implementation for User Story 3

- [ ] T019 [US3] Set `answerTokens` beside `contentBlocks` at both places in `src/ai/provider/toolloop.cpp` (FR-007): "the reported output tokens, or the request's output limit when none were reported"
- [ ] T020 [US3] In `estimateInputTokensUpperBound` in `src/ai/keys/budget.cpp`, add for each turn with kept blocks the missing part up to "the larger of `answerTokens` and the byte estimate with the thinking blocks"; every kept block except `text` and `tool_use` counts (FR-007); a request without kept blocks keeps its number (FR-008)

## Phase 6: Polish

- [ ] T021 Run the tests of quickstart.md on the commit with only the tests, after the lead's word for a build and with at least 760 GB free; the named cases must fail and the others pass (SC-006); log in `C:/GIT/MidiGenesis-tmp/`
- [ ] T022 Run the same tests and the areas `tests/ai`, `tests/core_standalone`, `tests/qt`, the command-line and the studio suites on the finished branch; an older test that expects 0 after a status of 500 or above is corrected and named in the commit
- [ ] T023 Plant each fault on its own, in a copy that isn't committed, and note the red test: (a) window limit back to every status of 400 or more; (b) shared rule without the upper bound 499; (c) shared rule without the exception for 408 and 499; (d) verb limit by kind alone; (e) usage given although a count is missing; (f) input 0 accepted; (g) estimate without `answerTokens`; (h) estimate without the bytes of the blocks; (i) 0 in place of the output limit when no usage came; (j) only the last returned answer counted; (k) `answerTokens` in the request fingerprint
- [ ] T024 [P] Say in `docs/architecture/README.md`, where the cost limits are described, what is booked when no usage is given, and link contracts/cost-decision.md
- [ ] T025 Have an outside reader check the folder against the code and tick `checklists/requirements.md` and `checklists/cost.md` from the written report only

## Dependencies

- T001 before everything. T002 and T003 before all tests.
- T004 to T008 and T013, T014, T016 to T018 are one commit of tests; T021 runs on it, before T009.
- US1: T009 before T010 and T011. US2 and US3 don't need US1; T010 and T020 change the same file one after the other.
- T022 and T023 after all changes; T025 last.

## Parallel work

- Tests: T006, T007, T008 and T018 are in files of their own. T004, T005, T016 and T017 share one file.
- Changes: T011, T012, T015 and T019 are in files of their own once T009 is done.

## Implementation strategy

User Story 1 alone already closes the gap a studio user meets most (O2). User Stories 2 and 3 follow in the same part. No task sends anything to a provider.
