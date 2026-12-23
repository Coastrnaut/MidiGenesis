# Tasks: Allowance reasons and a request history that keeps recovered and retried answers apart (MG-2449)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/intent-history.md

**Test regex (targeted run)**: `^(backlog\.r8_176\.ac0[1-4]|cli\.r8_176_requests_history|test_workspace_crash|test_provider_budget_sqlite|core\.provider_budget_standalone|governance\.(interface_index|r6_test_honesty))$`

## Phase 1: Setup

- [ ] T001 Write RESUME.md (stage, open tasks) in specs/2449-mg-2449-extends-mg-340-request-intent-journal-privacy-provider-conse/RESUME.md

## Phase 2: Foundational

- [ ] T002 Add migration src/workspace/schema/0012_request_journal_receipt_route.sql (next free number at implement time; MG-2529 also plans 0012) with `ALTER TABLE request_journal ADD COLUMN receipt_route TEXT CHECK (receipt_route IS NULL OR receipt_route IN ('dispatched','recovered'))` ("NULL = written before this feature or no receipt"); pin its SHA-256 in src/workspace/schema.cpp; 0001..0011 untouched
- [ ] T003 Add `enum class ReceiptRoute { Dispatched, Recovered }` with name helpers and `std::optional<ReceiptRoute> receiptRoute` to JournalEntry in include/midigenesis/workspace/store.h; keep it in MemoryWorkspaceStore (src/workspace/store.cpp) and read/write it in src/workspace_qt/sqlite_store.cpp (SELECT at :774, INSERT/UPDATE at :1249-1256; NULL reads nullopt)
- [ ] T004 Declare `RoleAllowance`, `roleAllowance()` in include/midigenesis/workspace/cost_token_view.h and `AnswerOrigin`, `HistoryRow`, `recordRecoveredReceipt`, `requestHistory` in include/midigenesis/workspace/request_journal.h with contract comments per contracts/intent-history.md

## Phase 3: User Story 1 - the role budget says why an allowance is clamped (P1)

**Independent test**: `backlog.r8_176.ac01`

- [ ] T005 [US1] `roleAllowance(store, label, role, journalLimitMicros)` in src/workspace/cost_token_view.cpp from the existing `addCaps` remaining arithmetic: per dimension (requests, input_tokens, output_tokens, cost) role, session and journal remainders, effective = min of limited ones, reason `none` | `session` | `journal_limit` | `no_role_budget` ("Ties: the role binds"), headline = first clamped dimension in that order, upper bound with a counted unknown cost, one clamp sentence via `formatCostMicros`
- [ ] T006 [US1] Reason clauses, codes unchanged: in src/workspace/provider_budget.cpp `admit()`/`reserve()` append `; clamped by session: ...` when the session budget refuses a call its role budget admits; in src/workspace/request_journal.cpp append `; journal limit: <limit>` to `ws.journal.budget` in `recordIntent` (:448) and the MG-341 retry refusal (:723)
- [ ] T007 [US1] Cases `ac01` in tests/core_standalone/intent_history_check.cpp on MemoryWorkspaceStore: each bound smallest in turn, no role budget, all unlimited, equal remainders, unknown cost upper bound; refusals from `recordIntent`, `resolve(Retry)` and `recordLinkedIntent` name their bound and reserve nothing; planted reversion (role remainder only) must fail

## Phase 4: User Story 2 - a recovered answer is never a retry's answer (P1)

**Independent test**: `backlog.r8_176.ac02`

- [ ] T008 [US2] In src/workspace/request_journal.cpp: `recordReceipt` stores `receipt_route = 'dispatched'`; new `recordRecoveredReceipt` shares its validation and transaction, accepts only an attempt in state uncertain with no candidate and no `abandon` resolution (else `ws.journal.state`), moves it uncertain -> completed, drives the task through the system reconcile move (or records `task_lifecycle: no_legal_move`), stores `receipt_route = 'recovered'` and a `candidate.recovered` event; never sends or fetches; `recover()` unchanged
- [ ] T009 [US2] Origin derivation in src/workspace/request_journal.cpp: `first` or `retry` (chain number and predecessor from `retry_of`, chain bounded by `kMaxAttemptsLimit`, `ws.retry.chain` otherwise) plus `recovered` when the route is `recovered`; NULL route with a candidate gives `originRecorded = false` (`not_recorded`), never `recovered`
- [ ] T010 [US2] Cases `ac02` in tests/core_standalone/intent_history_check.cpp: dispatched-then-recovered first attempt plus the person's retry with its own receipt (labels `first+recovered` and `retry 2`), a recovered retry (both marks), an ordinary answer, refused recovered route for intent / dispatched / abandoned / already-received attempts, pre-feature entry (`not_recorded`); planted reversion (route not written) must fail

## Phase 5: User Story 3 - request, response, candidate and edit apart after reopen (P2)

**Independent test**: `backlog.r8_176.ac03`, `cli.r8_176_requests_history`

- [ ] T011 [US3] `requestHistory(task)` in src/workspace/request_journal.cpp in one read snapshot: chains ordered by first attempt `createdAt` then id, each chain oldest first; per row outcome (`classifyOutcome`), charge (`countedMicros` or the linked ledger row's `attemptCharge`), mock flag (mock/replay profile id), request (digest, billable, dispatchedAt), response state, candidate (`candidateForAttempt`), edit (`none` | `pending` | `applied` (decision, version) | `rejected` | `not_applied` (stale, superseded) | `unknown` beyond the 10,000-decision scan); writes nothing
- [ ] T012 [US3] Read rows `requests history` and `budget allowance` in src/cli/studio/studio_provider.cpp per contracts/intent-history.md (read-only workspace allowed, no consent needed, nothing written); `reason` field added to the JSON of existing budget refusals
- [ ] T013 [US3] Cases `ac03` in tests/core_standalone/intent_history_check.cpp: a planted store copied into a fresh MemoryWorkspaceStore snapshot (reopen) with sent-no-response, response-no-candidate, pending, approved, rejected and stale rows; each row shows only its own facts; two reads identical; mock attempt flagged
- [ ] T014 [US3] CLI test tests/cli/studio/requests_history/ (`cli.r8_176_requests_history`) on a planted song with the mock provider only

## Phase 6: User Story 4 - the crash test checks the history order (P2)

**Independent test**: `backlog.r8_176.ac04`

- [ ] T015 [US4] Slot `historyOrderAfterKill` in tests/workspace_qt/test_workspace_crash.cpp reusing `runAndKill`/`requestCount`: at each kill point (intent-committed, dispatch-marked, after-send) reopen, `recover()`, read the history, compare order and labels with the expected list, a person's retry after reopen appears directly after its predecessor, request log adds 0 requests, two reads identical

## Phase 7: Polish

- [ ] T016 Register `backlog.r8_176.ac01..ac03` in tests/privacy_provider.cmake (`mg_test_program(mg_core_tests intent_history_check core_standalone/intent_history_check.cpp)`, PASS_REGULAR_EXPRESSION "intent_history_check: OK", TIMEOUT 300); `backlog.r8_176.ac04` in tests/qt/CMakeLists.txt as `mg_qt_tests test_workspace_crash historyOrderAfterKill` with the crash test's environment and RUN_SERIAL; `cli.r8_176_requests_history` in tests/cli/CMakeLists.txt; rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv where the core filter drops them; honesty entry in tests/r6/end_user_paths/honesty-reasons.json for the new driver program
- [ ] T017 Regenerate tests/resources/generated/reference/interfaces/interface-index.json for the two CLI rows; document them in docs/cli/README.md
- [ ] T018 Build the needed targets, run the test regex above, fill plan Results in specs/2449-mg-2449-extends-mg-340-request-intent-journal-privacy-provider-conse/plan.md, delete RESUME.md

## Dependencies

T002 -> T003 -> T004 -> (US1, US2). US3's T011 needs T009; T012 needs T005 and T011. US4's T015 needs T011.
T016..T018 after all stories.
Parallel: T005/T006 (cost_token_view.cpp, provider_budget.cpp) can overlap T008 (request_journal.cpp); test cases in
one file are sequential.

## Strategy

MVP is US1 + US2 (AC-1, AC-2). US3 adds AC-3, US4 adds AC-4. Split: the studio window display of the history and the
clamp sentence (src/gui/cost_token_panel.*, studio request panel) needs a new id in the studio window slot.
