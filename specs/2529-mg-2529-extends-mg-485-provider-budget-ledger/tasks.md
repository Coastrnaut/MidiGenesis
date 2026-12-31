# Tasks: Concurrent budget guards beyond one reservation (MG-2529)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/budget-guards.md

**Test regex (targeted run)**: `^(backlog\.r8_256\.ac0[1-3]|cli\.r8_256_budget_uncertainty|core\.provider_budget_(standalone|concurrency|crash)|test_provider_budget_sqlite|governance\.(interface_index|r6_test_honesty))$`

## Phase 1: Setup

- [X] T001 Write RESUME.md (stage, open tasks) in specs/2529-mg-2529-extends-mg-485-provider-budget-ledger/RESUME.md

## Phase 2: Foundational

- [X] T002 Add migration src/workspace/schema/0012_provider_budget_guards.sql (next free number at implement time) with nullable columns `provider_budgets.max_call_cost_micros` ("0..kMaxCostMicros; NULL/0 = no cost policy"), `provider_budgets.breaker_threshold` ("0..1000; NULL/0 = no breaker") and `provider_attempts.retained_context_tokens` ("0..kMaxReservedTokens; NULL reads 0"); pin its SHA-256 in src/workspace/schema.cpp; 0001..0011 untouched
- [X] T003 Add `maxCallCostMicros`, `breakerThreshold` to ProviderBudgetRecord and `retainedContextTokens` to ProviderAttemptRecord in include/midigenesis/workspace/store.h; keep them in MemoryWorkspaceStore (src/workspace/store.cpp) and read/write them in src/workspace_qt/sqlite_store.cpp (NULL → old route)
- [X] T004 Add `ReservationRequest.retainedContextTokens`, `PlanEligibility`, `UncertaintyView`, `setGuards`, `resetBreaker`, `eligibility`, `uncertaintyView` declarations with contract comments in include/midigenesis/workspace/provider_budget.h

## Phase 3: User Story 1 - every admission rule holds under parallel calls (P1)

**Independent test**: `backlog.r8_256.ac01`

- [X] T005 [US1] In src/workspace/provider_budget.cpp `admit()`/`reserve()`: add retained context to every input-token check, refuse above the per-call ceiling with `ws.budget.cost_policy` (unknown cost under a ceiling → `ws.budget.cost_unknown`), refuse with `ws.budget.breaker_open` when the newest K settled sent attempts after the last `budget.breaker_reset` are all failed_sent or uncertain; order breaker, cost policy, role, session; all inside the existing write transaction
- [X] T006 [US1] `setGuards` (person only, `ws.budget.not_permitted`; negative or out-of-range → `ws.budget.limits`) and `resetBreaker` (person only, writes `budget.breaker_reset` event, sends nothing) in src/workspace/provider_budget.cpp
- [X] T007 [US1] Concurrency cases in tests/core_standalone/budget_guards_check.cpp (`ac01`): 100 runs per rule of 4x-oversubscribed racing reservers on MemoryWorkspaceStore (retained context, cost policy, breaker with the K-th failure settled mid-race); old-route case with no guards gives the MG-485 admissions; crash-recovered uncertain attempts count for the breaker; planted fault (check moved outside the transaction) must fail

## Phase 4: User Story 2 - plan eligibility separate from one reservation (P1)

**Independent test**: `backlog.r8_256.ac02`

- [X] T008 [US2] `eligibility(request, calls)` on a read transaction in src/workspace/provider_budget.cpp: cumulative N worst-case calls, returns eligible, callsThatFit, bindingLimit, bindingBudget; `ws.budget.plan` for calls outside 1..10000; N = 1 gives the same verdict and code as `reserve`
- [X] T009 [US2] Replace the private `admission()` duplicate in src/cli/studio/studio_provider.cpp with the ledger's `eligibility`; `budget check` gains `"calls"` (integer 1..10000, default 1) and result `eligibility` {eligible, calls, calls_that_fit, binding_limit}; existing fields unchanged
- [X] T010 [US2] Cases in tests/core_standalone/budget_guards_check.cpp (`ac02`): 3-of-5 fit answer with byte-identical ledger before/after, eligible-then-refused race, 64 racers all answered within 5 s (`ws.store.busy` counts as an answer and is never retried)

## Phase 5: User Story 3 - uncertainty view after a limit (P2)

**Independent test**: `backlog.r8_256.ac03`, `cli.r8_256_budget_uncertainty`

- [X] T011 [US3] `uncertaintyView(label)` in src/workspace/provider_budget.cpp: groups uncertain, retained (journal entry links the attempt via `request_journal.provider_attempt_id` and its outcome is committed), completed_no_result, failed, cancelled, open; group charges; mock flag from mock/replay profile ids; read-only
- [X] T012 [US3] New read row `budget uncertainty` and write rows `budget set` guards fields plus `budget breaker-reset` (person) in src/cli/studio/studio_provider.cpp per contracts/budget-guards.md
- [X] T013 [US3] Cases in tests/core_standalone/budget_guards_check.cpp (`ac03`): planted session (2 uncertain, 3 retained, 1 completed without result, refusals, one mock attempt) each in exactly one group; no state change on read
- [X] T014 [US3] CLI test tests/cli/studio/budget_uncertainty/ (`cli.r8_256_budget_uncertainty`) on a planted workspace with the mock provider only

## Phase 6: Polish

- [X] T015 Register `backlog.r8_256.ac01..ac03` in tests/privacy_provider.cmake (PASS_REGULAR_EXPRESSION "budget_guards_check: OK", TIMEOUT 300) and `cli.r8_256_budget_uncertainty` in tests/cli/CMakeLists.txt; add rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv where the core filter drops them; honesty entry in tests/r6/end_user_paths/honesty-reasons.json if a new driver program is used
- [X] T016 Regenerate tests/resources/generated/reference/interfaces/interface-index.json for the new CLI rows; document the commands in docs/cli/README.md
- [ ] T017 Build the needed targets, run the test regex above, fill plan Results in specs/2529-mg-2529-extends-mg-485-provider-budget-ledger/plan.md, delete RESUME.md
  The results stand in plan.md, section Results (2026-12-31, from the log of gate 37). There is no RESUME.md. Box open: a reader compares them with the log.

## Dependencies

T002 → T003 → T004 → (US1, US2, US3). US2's T009 needs T008; US3's T012 needs T011. T015..T017 after all stories.
Parallel: T007, T010, T013 are cases in one file (sequential); T009 and T011 touch different files [can overlap].

## Strategy

MVP is US1 (AC-1). US2 adds AC-2, US3 adds AC-3. Split: the studio window display of the view and breaker state
(src/gui/provider_studio.cpp) needs a new id in the studio window slot.

## Phase 7: Convergence

- [x] T018 (gate 30, run 20261230T205951Z at 1071ab1513, C:/GIT/MidiGenesis-tmp/evidence-backup-g30/test-product.log, sha256 cd67b8a57e: backlog.r8_256.ac01 no. 6211 Passed) Raise the concurrent-reservation runs in tests/core_standalone/budget_guards_check.cpp (`ac01`) to 100 per rule (retained context, cost policy) and add the breaker race: racing reservers while the K-th failed-after-send attempt settles mid-race, admitted count equal to the allowed count every run per SC-001 (partial)
- [x] T019 (the same log and test, no. 6211; the faults are planted inside the test: breakerRace(true) and plantedOutsideTransaction) Add the planted fault of T007 in tests/core_standalone/budget_guards_check.cpp: a reserve that runs the cost-policy or breaker check outside the write transaction must let the racers pass together and fail the case per FR-004 (missing)
- [x] T020 (the same log, backlog.r8_256.ac02 no. 6212 Passed) In `ac02` compare the stored attempts and usage rows before and after an eligibility check (byte-identical) and race the eligible-then-refused case (eligibility says eligible, racers take the room, the later reserve is refused) per SC-002 / FR-006 (partial)

## Phase 8: Convergence

- [ ] T021 (reopened 2026-12-31: by ruling 581 the ledger note isn't enough, a person must be able to use the retained context; the way in is in converge.md. Before: met by its second way, the ledger note that no product call retains context; no test drives it. Independent reader: yes, the note is there and true to the code, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 1, kept as reads-g34d-block1.md, sha256 e95547ca30, read at cd0451833d; the owner's answer of 12-30 21:08 on text-only boxes, closeout/owner-answers-gate-17.txt) Pass the real retained-context token count into ReservationRequest.retainedContextTokens from the product reservation builders (reservationFor in src/cli/studio/studio_provider.cpp:211 and the studio's budgeted-provider reservations), with a registered tier_gate test that drives a product entry point and shows the retained context counted, or record in the ledger notes that no product call retains context, per FR-001 (partial)
