# Tasks: Cost limits count enough

**Input**: Design documents from `specs/5240-mg-5240-limits-count-enough/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cost-decision.md, quickstart.md

**Tests**: asked for in the spec (SC-001 to SC-012). They come first in each of the four parts (O2, O3, O4, the clock), in a commit of their own, so that they can run red on the code before the change. Only stand-ins answer: no
provider, no key store, no paid test client.

**Boxes**: a box is ticked only when a build or test log, or an outside reader's report, proves the task (TICK-RULE.md); the source is named beside it. `mg5240-run/` and `closeout/` lie in `C:/GIT/MidiGenesis-tmp/`.

**Numbers**: T001 to T025 keep the numbers that the outside reader's first report uses. T026 to T031 came with ruling 457, T032 to T037 with ruling 458 and the clock, T038 to T041 with the reader of the finished code (its points P1 to P3). They stand where they are done, so the numbers don't run in order everywhere.

## Phase 1: Setup

- [ ] T025 Have an outside reader read the folder again after ruling 457, before any code, and tick `specs/5240-mg-5240-limits-count-enough/checklists/requirements.md` and `specs/5240-mg-5240-limits-count-enough/checklists/cost.md` from the written report only
- [ ] T001 After the lead's word that `feat/mg-4843-4802-gate10` is fixed: merge it into `feat/mg-5240-limits-count-enough`, read the four places of FR-001 again in `src/ai/keys/budget.cpp`, `src/ai/api_verb_route.cpp`, `src/ai/keys/key_ring.cpp` and `src/ai/keys/spend_record.cpp`, and correct the "Design" table in `specs/5240-mg-5240-limits-count-enough/plan.md` when a place has moved. No code before this

## Phase 2: Foundational

- [ ] T002 In `include/midigenesis/ai/provider.h` add `answerTokens` (last field of `ChatTurn`, `std::int64_t`, default 0, "in memory only: not sent, not hashed, not logged, not stored") and `knownFree` (last field of `ProviderFailure`, `bool`, default false, "true only when the service is known not to bill the failure"). Declare and write, used by nobody yet and each with the commit that needs it, the function that knows Claude's own address (`include/midigenesis/qt/claude.h`, `src/qt/claude.cpp`), the one that finds words that name the context (`include/midigenesis/ai/resilience.h`, `src/ai/provider/resilience.cpp`) and the one that gives the higher amount for one good count (`include/midigenesis/ai/budget.h`, `src/ai/keys/budget.cpp`), so that the tests build
- [x] T003 (all named tests run and pass: `mg5240-run/green2-test.log`, ca42fe2193) Register the new Qt-free program `cost_counts_enough_check` as `core.mg5240_endings`, `core.mg5240_limits` and `core.mg5240_estimate` in `tests/core/CMakeLists.txt`, and the new studio test `test_mg5240_failed_request_counts` in `tests/qt/CMakeLists.txt`

## Phase 3: User Story 1 - A failed paid request counts in every limit (Priority: P1)

**Goal**: one decision for an ending without usage, in the window limit, the verb limit, the key limit and the cost record.

**Independent Test**: `core.mg5240_endings`, `core.mg5240_limits`, the new cases of `core.r6_multikey_failure_costs`, `core.api_verb_route` and `test_claude_batch_route`, and `test_mg5240_failed_request_counts`.

### Tests for User Story 1

- [ ] T004 [US1] Write the case `endings` in `tests/core_standalone/cost_counts_enough_check.cpp`: one table, written by hand in the test, that runs through all four places: the window limit, the verb limit (the verb route with a stand-in and a temporary budget journal), the key limit and the request's cost record (SC-001). Its rows: the statuses 400, 401, 402, 403, 404, 408, 409, 413, 422, 424, 429, 498, 499, 500, 502, 503, 504, 520 and 529, each from Claude's own address and from a compatible one; from a compatible address also a 400 recognised as a spend limit one that is too long for the context, and one that only says "too long" (worst case); "too long" with 413, and with 422 (worst case); a rate and a spend error with a status of 500; a timed-out and an overloaded error with 400; inside a started answer the rate, billing, credential, permission, "not found", invalid, "too long" and server error (worst case everywhere); lost, cancelled after sending, unreadable, cut off; stopped before sending; and the two exceptions of FR-002 as they are written. Beside it: a declined answer with reported usage books that usage (FR-003), and a usage in an error never lowers the worst case (FR-016, ruling 462); an `errored` request of a batch books 0 from Claude's own address with every status, and follows the table from another one; a cancelled and an expired one keep the worst case
- [ ] T005 [US1] Write the case `limits` in `tests/core_standalone/cost_counts_enough_check.cpp`: a cost limit with room for one worst case; after a 529 the next request is refused before sending, after a 429 it is sent (SC-002); the token limits count the worst case too; the number of requests sent with 429, 500 and 529 stays that of today (FR-011)
- [ ] T006 [P] [US1] Fit the table in `tests/ai/multikey/multikey_check.cpp` to the closed list: its plain 400 and its "too long" with 400 get the mark `knownFree`; add both without it, 409, 422, 499, 408 and 500 with refusal kinds, and a spend refusal with status 500 that stores no confirmed carry-over
- [ ] T007 [P] [US1] Add to `tests/ai/budget/api_verb_route_check.cpp` what the table of T004 can't show: the state of each call in the journal; "too long" with 400 and 413 leaves the whole limit free for the next verb; the key ring's own refusal before sending books 0; the words and the stop after a spend error, also inside a started answer, are those of today (FR-012, SC-010)
- [ ] T008 [P] [US1] Write `tests/gui/test_mg5240_failed_request_counts.cpp`: the studio window offscreen, a request in Compose (not an AI verb of a song: the verb limit already keeps the worst case for a 529 today, so with a verb the wrong limit could stop the second request), a stand-in service that answers 529, a cost limit with room for one request. The second request isn't sent, the stand-in has seen one request, and the sentence shown is the window limit's own, word for word as today (SC-010). The same with 429: two requests
- [ ] T026 [P] [US1] Add to `tests/qt/test_claude_batch_route.cpp`: the origin function says yes for `https://api.anthropic.com`, with `:443`, in capitals and with a last dot, and no for `http://`, another port, a longer host name that starts with it, a user name in front of another host, and an address on this computer; a stand-in on this computer that speaks Claude's format and answers a plain 400 leaves `knownFree` false; an `errored` result gets the mark at Claude's own address and not at another one, a cancelled and an expired one never. In `tests/unit/test_resilience.cpp`: `classifyHttpError` sets the mark for the code `context_length_exceeded` and for words that name the context, with status 400 only, and not for "the request took too long" or "the generated answer is too long"

### Implementation for User Story 1

- [x] T009 [US1] (core.r6_multikey_failure_costs and core.mg5240_endings: red in `mg5240-run/red1-O2-test.log`, c38bfc7ba6; green in `green2-test.log`, ca42fe2193) In `keyRingCostWithoutUsage` in `src/ai/keys/key_ring.cpp`, let a refusal and a spend refusal be `Release` only with "401, 402, 403, 404, 413, 429; 400 when `knownFree`, or when the kind is spend limit"; every other status keeps the reservation. The rule for a cancel stays (exception 1). Update the comment in `include/midigenesis/ai/key_ring.h`
- [x] T027 [US1] (test_resilience and test_claude_batch_route: red in `mg5240-run/red1-O2-test.log`, c38bfc7ba6; green in `green2-test.log`, ca42fe2193; the line for a normal request, which no test reaches, was read in `closeout/judge-5240.md`) Set `knownFree` in `ClaudeMessagesProvider::send` in `src/qt/claude.cpp` on a status 400, and in `src/qt/claude_batch.cpp` on an `errored` result only, both from the address the request went to and through the function of T002; at another address, and in `classifyHttpError` in `src/ai/provider/resilience.cpp`, on a 400 that is too long and names the context
- [x] T010 [US1] (core.mg5240_limits and test_mg5240_failed_request_counts: red in `mg5240-run/red1-O2-test.log`, c38bfc7ba6; green in `green2-test.log`, ca42fe2193) In `BudgetedProvider::recordResult` in `src/ai/keys/budget.cpp`, ask the shared rule in place of `httpStatus >= 400`; the two reasons in contracts/cost-decision.md stay word for word
- [x] T011 [US1] (core.api_verb_route: red in `mg5240-run/red1-O2-test.log`, c38bfc7ba6; green in `green2-test.log`, ca42fe2193) In `settleFor` in `src/ai/api_verb_route.cpp`, book 0 exactly when the shared rule or `failedBeforeSending` says 0, "too long" included, as `SpendRefused`, `RateLimited` or `NotSent` by kind; otherwise `Uncertain`. Choose the outcome text and the stop after a spend error by the failure's kind
- [ ] T012 [P] [US1] In `BatchSender::book` in `src/ai/provider/batch_send.cpp`, book 0 for a failed request when `knownFree`, and ask the shared rule otherwise; name in the comment the page that says that errored requests aren't billed

- [ ] T032 [P] [US1] Add to `tests/qt/test_claude_batch_route.cpp` (FR-013, SC-011): for each status of T004 and both kinds of address the outcome of a submission that isn't taken; from a stand-in on this computer 409, 422, 499, 520 and a plain 400 are "unknown", the closed list is "refused"; after "unknown" the ledger holds the worst case of the batch and a second submission isn't made by itself
- [x] T033 [US1] (`submissionNotTaken` and `uncertainIsNotResent` of test_claude_batch_route: red in `mg5240-run/red1-O2-test.log`, c38bfc7ba6; green in `green2-test.log`, ca42fe2193) In `submit` in `src/qt/claude_batch.cpp`, decide through one function that gets the answer's failure and whether anything had left: refused only when nothing left or the shared rule says `Release` (FR-013). Keep the whole failure in the internal answer, marked by the address

## Phase 4: User Story 2 - A usage without counts is not a free answer (Priority: P2)

**Goal**: a compatible answer without real counts keeps the worst case; a local server stays without cost.

**Independent Test**: the new cases of `test_local_compatible`, and `core.mg5240_limits`.

### Tests for User Story 2

- [ ] T013 [US2] Add to `tests/qt/test_local_compatible.cpp`: each broken usage of FR-004 (no input count, no output count, empty object, only the total, input 0, negative, fraction, text, null) from a stand-in on this computer whose model has a price in the test's table (the price makes it cost; the reading of the usage is the same for every address) and whose answer names exactly the model asked for (without a name ruling 454 keeps the worst case anyway, and the test could be green without the change); the answer's text is kept, the usage isn't given, the window limit and the song's record keep the worst case (SC-003). Good counts and output 0 are booked as today
- [ ] T014 [US2] Add to `tests/qt/test_local_compatible.cpp`: a reasoning breakdown that is negative, a fraction, a text or null leaves the usage given and the breakdown not given (FR-005, SC-008). As counter-checks that are green before the change too: a local server without a price adds no known cost with a usage without counts and with status 500, and the next request goes out (FR-006)
- [ ] T028 [US2] Add to the case `limits` in `tests/core_standalone/cost_counts_enough_check.cpp`, for a usage with one good count (FR-004, SC-003): input above the estimate, output above the limit, and each below; the window limit, the song's record, the verb limit, the key limit, the request's cost record and the booking of a batch book the same number, computed in the test; the cost is shown as unknown; without a price nothing is added; an answer of Claude that broke off keeps the worst case as today

### Implementation for User Story 2

- [x] T015 [US2] (`brokenUsageIsNotGiven` and `reasoningCountDecidesNothing` of test_local_compatible: red in `mg5240-run/red2-O3-test.log`, d013663a25; green in `green2-test.log`, ca42fe2193) In `OpenAiCompatibleProvider::send` in `src/qt/llm.cpp`, set `reported` only when "the input count is a whole number of 1 or more and the output count one of 0 or more"; otherwise keep the good count and set the other to 0; read the reasoning breakdown only as "a whole number of 0 or more"
- [x] T029 [US2] (core.mg5240_limits, "input above the estimate" for window, cost record, key, song and verb: red in `mg5240-run/red2-O3-test.log`, d013663a25; green in `green2-test.log`, ca42fe2193) Book the higher amount for a usage with one good count ("input tokens = the larger of the estimate and the good input counts; output tokens = the larger of the output limit and the good output count; amount = the larger of the worst case and these tokens at the price asked for") through the function of T002, in `BudgetedProvider::recordResult` in `src/ai/keys/budget.cpp` (which also hands it to the request's cost record), `src/ai/keys/key_ring.cpp`, `src/ai/api_verb_route.cpp`, `src/workspace/provider_budget.cpp` and `src/ai/provider/batch_send.cpp`

## Phase 5: User Story 3 - The estimate holds the returned thinking (Priority: P3)

**Goal**: the estimate of a step is never below what its returned answers are billed.

**Independent Test**: `core.mg5240_estimate` and the new case of `test_api_thinking_roundtrip`.

### Tests for User Story 3

- [ ] T016 [US3] Write the case `estimate` in `tests/core_standalone/cost_counts_enough_check.cpp` (FR-007, FR-008): answers with empty thinking text that reported 100, 20,000 and 60,000 output tokens (SC-004, the sum computed in the test); a long signature with a small reported number (the bytes count); hidden thinking of an unknown block type; two earlier answers, both counted; an answer without usage counts the request's output limit; requests without returned thinking, with tool calls, tool results and a schema, give the numbers written in the test, taken from the code before the change (SC-005)
- [ ] T017 [US3] Add to the same case a tool loop with a stand-in model and a cost limit with room for the next step only without the thinking: the step is refused before sending and the staged notes are kept; for the second request, the cost preview, the window's reserve, the song's reserve, the key's reserve and the request's cost record show the same input tokens (FR-009, SC-009)
- [ ] T018 [P] [US3] Add to `tests/qt/test_api_thinking_roundtrip.cpp`: the second step's body, its request fingerprint and the audit record are the same with and without `answerTokens` (FR-010, SC-007; green before the change too, proven by the faults (k), (l) and (m)), and the estimate of the second step isn't below the first answer's output tokens

### Implementation for User Story 3

- [x] T019 [US3] (core.mg5240_estimate, the tool loop's step over the limit: red in `mg5240-run/red3-O4-test.log`, 2b4d599a4c; green in `green2-test.log`, ca42fe2193) Set `answerTokens` beside `contentBlocks` at both places in `src/ai/provider/toolloop.cpp` (FR-007): "the reported output tokens, or the request's output limit when none were reported"
- [x] T020 [US3] (core.mg5240_estimate and test_api_thinking_roundtrip: red in `mg5240-run/red3-O4-test.log`, 2b4d599a4c; green in `green2-test.log`, ca42fe2193) In `estimateInputTokensUpperBound` in `src/ai/keys/budget.cpp`, add for each turn with kept blocks the missing part up to "the larger of `answerTokens` and the byte estimate with the thinking blocks"; every kept block except `text` and `tool_use` counts (FR-007); a request without kept blocks keeps its number (FR-008)

## Phase 5b: User Story 4 - A clock that was set back (Priority: P3)

**Goal**: a decision and the calls around it keep their order.

**Independent Test**: the case `cost_record_clock` of `core.api_verb_route`.

- [ ] T034 [US4] In `include/midigenesis/ai/api_verb_route.h` declare the test clock `nowForTest` in `Options`, used by nothing yet, and add to `tests/ai/budget/api_verb_route_check.cpp` the case `cost_record_clock` (SC-012): a call, the clock an hour back, a new cost record: accepted, the next request goes out, the call counts once; a call after that decision that the record loses is named as missing and counts in the next decision; two decisions in a row with the clock still back
- [x] T035 [US4] (core.mg5240_cost_record_clock: red in `mg5240-run/red4-US4-test.log`, 265fed3476; green in `green2-test.log`, ca42fe2193) In `src/ai/api_verb_route.cpp` date the decision at "the later of now and the latest call it counts + 1 ms" and the open line at "the later of now and the last decision about the song's record" (FR-014)
- [ ] T036 [US4] Write the faults down as in T023: the decision at the plain clock; without the 1 ms; the open line at the plain clock

## Phase 5c: What the reader of the code found (Priority: P2)

- [ ] T038 [US2] Declare `ProviderFailure::usage` in `include/midigenesis/ai/provider.h` and write the tests first (FR-004, FR-015, FR-016, SC-013): `tests/unit/test_stream.cpp`, `tests/qt/test_claude_messages.cpp`, `tests/qt/test_local_compatible.cpp`, `tests/qt/test_claude_batch_route.cpp`, and `errorsThatNameTokens` with the batch in `tests/core_standalone/cost_counts_enough_check.cpp`
- [x] T039 [US2] (`usageNeedsBothCounts` of test_claude_messages and test_stream: red in `mg5240-run/red5-P1P3-test.log`, dada06f82e; green in `green2-test.log`, ca42fe2193) Count an input of 0 as not given in both readers of Claude's format: `src/qt/claude.cpp` and `src/ai/provider/stream.cpp` (FR-004)
- [x] T040 [US2] (`aRefusedAnswerKeepsItsCounts` and `anErrorCanNameItsUsage` in test_stream, test_claude_messages and test_local_compatible, test_claude_batch_route, core.mg5240_limits: red in `mg5240-run/red5-P1P3-test.log`, dada06f82e; green in `green2-test.log`, ca42fe2193) Keep the counts of a whole answer that is refused, in `src/qt/llm.cpp`, `src/qt/claude.cpp` and `src/ai/provider/stream.cpp`, and read the usage in the body of an error in both clients and in `src/qt/claude_batch.cpp`; let `keyRingCostWithoutUsage` and `BatchSender::book` keep the worst case when an error names a token (FR-015, FR-016)
- [x] T042 [US2] (`unknownPriceAboveTheWorstCase` and both `anErrorCanNameItsUsage`: red in `mg5240-run/red6-462-test.log`, 614cb34257; green in `green2-test.log`, ca42fe2193) Write the tests first (FR-016, FR-017, SC-013, SC-014): `errorsThatNameTokens` with the tokens and a limit that expects the model's name, and `unknownPriceAboveTheWorstCase`, in `tests/core_standalone/cost_counts_enough_check.cpp`; the two `anErrorCanNameItsUsage` as the studio sets up a paid address, in `tests/qt/test_claude_messages.cpp` and `tests/qt/test_local_compatible.cpp`
- [x] T043 [US2] (the same tests, green in `mg5240-run/green2-test.log`, ca42fe2193) Let the usage in an error count as not given in `src/qt/claude.cpp` and `src/qt/llm.cpp` (FR-016); hand the higher amount to the request's cost record in `src/ai/keys/budget.cpp` (FR-017)
- [x] T041 (`closeout/judge-5240.md`, third part, "Boxes", 42a4076a8e, and its addendum, ca42fe2193) Have an outside reader read FR-015, FR-016, FR-017, the changed FR-004 and their code (after T042 and T043)

## Phase 6: Polish

- [x] T021 (`mg5240-run/red.txt` with the free space, and `red1-O2`, `red2-O3`, `red3-O4`, `red4-US4`, each `-test.log`: c38bfc7ba6, d013663a25, 2b4d599a4c, 265fed3476. The named cases fail. Two others were red too: core.cloud_regression still expected 0 after a 529 until 5ecd1ebe8f, and one row of core.mg5240_estimate used a tool id twice until 0077021e91) For each of the three parts, run its tests of quickstart.md on the code before its change, with at least 760 GB free; the named cases must fail and the others pass (SC-006); log in `C:/GIT/MidiGenesis-tmp/`
- [ ] T022 Run the same tests and the areas `tests/ai`, `tests/core_standalone`, `tests/qt`, the command-line and the studio suites on the finished branch; an older test that expects 0 after a status outside the closed list, or after a 400 that isn't known to be free, is corrected and named in the commit
- [ ] T023 Write each fault down as a patch outside the repository. They run only after the owner has been asked: each on its own, in a copy that isn't committed, with the red test noted: (a) window limit back to every status of 400 or more; (b) a status of 500 or above added to the closed list; (c) 408 and 499 added to it; (d) verb limit by kind alone; (e) usage given although a count is missing; (f) input 0 accepted; (g) estimate without `answerTokens`; (h) estimate without the bytes of the blocks; (i) 0 in place of the output limit when no usage came; (j) only the last returned answer counted; (k) `answerTokens` in the request fingerprint; (l) `answerTokens` in the sent body; (m) `answerTokens` in a stored file; (n) "too long" held again in the verb limit; (o) a plain 400 from a compatible address free; (p) every unknown 4xx free; (q) 409 and 422 free; (r) `knownFree` always true; (s) `knownFree` never true in a batch; (t) a failed request of a batch at another address free; (u) one good count ignored, once for each of the six places; (v) a place with an estimate of its own; (w) the bare words "too long" free at a compatible address; (x) a cancelled or expired request of a batch marked as free
- [ ] T024 [P] Say in `docs/architecture/README.md`, where the cost limits are described, what is booked when no usage is given, and link contracts/cost-decision.md
- [ ] T030 [P] Correct in `docs/guides/ai-composer.md`, "The ledger", the sentence that error responses with no usage are assumed not billed: only the refusals of the closed list are; every other error keeps the worst case
- [x] T037 (`closeout/judge-5240.md`, third part, "Boxes", 42a4076a8e) Have an outside reader read FR-013, FR-014, User Story 4 and the correction in FR-003, which came after the second reading
- [x] T031 (`closeout/judge-5240.md`, third part, "Boxes", 42a4076a8e; no code changed since) Have an outside reader compare the finished code with the folder, the line that sets `knownFree` for a normal request in `src/qt/claude.cpp` included (no test can reach it without the real address)

## Dependencies

- T025, then T001, before everything else. T002 and T003 before all tests.
- T004 to T008, T026, T013, T014, T028 and T016 to T018 come before the changes of their story, and T021 runs between them.
- Commits: O2 = US1, O3 = US2, O4 = US3, the clock = US4; for each part first the tests, then the change.
- US1: T009 before T010, T011, T012 and T027. US3 needs neither US1 nor US2. T029 changes the same files as T009 to T012, so it comes after them; T020 after T029.
- T022 and T023 after all changes; T031 last.

## Parallel work

- Tests: T006, T007, T008, T018 and T026 are in files of their own. T004, T005, T016, T017 and T028 share one file, T013 and T014 another.
- Changes: T011, T012, T015, T019 and T027 are in files of their own once T009 is done.

## Implementation strategy

User Story 1 alone already closes the gap a studio user meets most (O2). User Stories 2 and 3 follow in the same part. No task sends anything to a provider.
