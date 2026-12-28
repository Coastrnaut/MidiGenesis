# Tasks: Parallel role outputs are kept and paid work is budgeted honestly (MG-4723)

**Input**: `specs/4723-mg-4723-parallel-output-kept-and-budget/` (spec.md, plan.md, research.md, data-model.md,
contracts/batch-report.md, quickstart.md)

Carried over from MG-4708's tasks.md (lead 2026-12-25: FR-001..FR-006 belong to MG-4723), same ids and wording. All are
open: they were ticked there before evidence, and the code on this branch has not been built since.

**Tests**: requested by the spec (every FR has a planted-fault test). Targets: `core.parallel_roles_standalone`
(tests/core_standalone/parallel_roles_check.cpp), `core.full_song_standalone` (tests/core_standalone/full_song_check.cpp),
`core.concurrent_realisation` (tests/workspace/concurrent_realisation/concurrent_realisation_check.cpp),
`core.provider_budget_standalone` (tests/core_standalone/provider_budget_check.cpp).

## Phase 1: Setup

- [ ] T001 Merge the current integration tip into feat/mg-4670-4708-lostwork; build mg_core_tests and run the four tests above as the baseline

## Phase 2: Foundational

- [ ] T002 Add `kWorstCaseOutputTokens = 128000` and `worstCaseOutputTokens(const StructuredRequest&, std::optional<std::int64_t> modelMax)` (returns `maxTokens` when > 0, else `modelMax` when known and > 0, else 128000) in include/midigenesis/ai/model_parameters.h and src/ai/provider/model_parameters.cpp; unit cases for the three branches in an existing model-parameters check

## Phase 3: User Story 1 - A paid answer that cannot join the merged draft is kept (P1) MVP

**Independent test**: a batch with candidates off and a `merged_draft` result lists the job with a candidate that loads.

- [ ] T003 [US1] Case in tests/core_standalone/parallel_roles_check.cpp: `storeJobCandidates = false`, two disjoint-by-footprint jobs where the second patch does not apply on the merged draft → second job `conflict`/`merged_draft` with a non-empty `candidateRecordHash` and the candidate loads; a merged job gets no candidate (FR-001); red first
- [ ] T004 [US1] In src/orchestration/parallel_roles.cpp `:549-556` store the result with `storeIngestedCandidate` (same arguments as `:529-530`) when `jr.candidateRecordHash` is empty, before pushing the job; return the store error on failure
- [ ] T005 [US1] Case in tests/core_standalone/full_song_check.cpp: a window that ends `merged_draft` → the stage report names its candidate (FR-002); and in tests/workspace/concurrent_realisation/concurrent_realisation_check.cpp the arm outcome record carries the candidate id; red first
- [ ] T006 [US1] Carry `candidateRecordHash` into the window records and report of src/orchestration/full_song_workflow.cpp (`:874-878`) and the track outcomes of src/orchestration/concurrent_realisation.cpp (`:221-226, :246-251`); keep `storeJobCandidates = false` there (merged results still live in the merged draft)

## Phase 4: User Story 2 - Budgets reserve the worst case and settle honestly (P1)

**Independent test**: a no-limit request against a 100000-token budget is refused with zero sends; a 5000-token reply to a
1000-token limit is charged 5000 and records 4000 overreported.

- [ ] T007 [US2] Cases in tests/core_standalone/parallel_roles_check.cpp: (a) budget 100000, request `maxTokens = 0` → refused `orch.parallel.budget_tokens`, inner fake sees zero sends (FR-003); (b) request limit 1000, fake reports 5000 output → usage charges the full 5000 output (uncapped), `overreportedTokens == 4000`, and the report JSON has `"overreported_tokens": 4000` (FR-004); (c) with role shares on, the job's share is charged the same uncapped figure; (d) `fingerprintMax = 200000` passed to the `SharedBudgetProvider` constructor makes a no-limit request reserve 200000 output; red first
- [ ] T008 [US2] In include/midigenesis/orchestration/parallel_roles.h add `Ticket::outputLimit`, `SharedBudgetUsage::overreportedTokens` and the optional `SharedBudgetProvider` constructor argument `std::optional<std::int64_t> fingerprintMax = std::nullopt` (after `inputEstimate`); change `settle` to take input and output parts (keep a nullopt "unknown usage" path charging the whole reservation); update the budget JSON writer to emit `overreported_tokens`
- [ ] T009 [US2] In src/orchestration/parallel_roles.cpp `SharedBudgetProvider::send` (`:235`) reserve `inputEstimate_ + worstCaseOutputTokens(req, fingerprintMax_)`; pass input (incl. cache tokens) and output separately to `settle` (`:245-248`); in `SharedBudget::settle` (`:203-213`) charge `input + output` uncapped to usage and to the role share, and add `max(0, output - outputLimit)` to `overreportedTokens`
- [ ] T010 [US2] Case in tests/core_standalone/provider_budget_check.cpp: `PersistentBudgetProvider::reservationFor` on a request with `maxTokens = 0` reserves output tokens equal to the worst case and a cost not lower than those tokens priced (FR-005); red first
- [ ] T011 [US2] In src/workspace/provider_budget.cpp `:815` add the optional constructor argument `std::optional<std::int64_t> fingerprintMax = std::nullopt` (after `prices`, include/midigenesis/workspace/provider_budget.h) and use `worstCaseOutputTokens(req, fingerprintMax_)` and estimate the cost (`:827`) from a copy of the request whose `maxTokens` is that worst case
- [ ] T011a [US2] Case in tests/core_standalone/full_song_check.cpp and tests/workspace/concurrent_realisation/concurrent_realisation_check.cpp: with default options every window request the fake provider receives has `maxTokens` ≥ 1 (4096 by default), so a 100000-token batch budget does not refuse it under the 128000 worst case (FR-006)

## Phase 5: Planted faults and polish

- [ ] T012 Planted faults, one at a time, each restored: T004 removed (T003 red), T006 candidate dropped (T005 red), `max(0, maxTokens)` back in T009 (T007a red), settle charge capped at the limit (T007b red), overreport count dropped (T007b red), `max(0, maxTokens)` back in T011 (T010 red), a window request with `maxTokens = 0` (T011a red); record outcomes in the commit message
- [ ] T013 Name the golden-state changes before the part joins: any golden full-song or concurrent report holding a `merged_draft` window (candidate id) and every report with the budget block (`overreported_tokens: 0`); update them in the part's own commit
- [ ] T014 Targeted tests after the final merge: `ctest -R "core\.(parallel_roles_standalone|full_song_standalone|concurrent_realisation|provider_budget_standalone)|core\.model_parameters"` through the test pool, log in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4723/; tick T002-T013 only from that log and the plant runs
- [ ] T015 Part user-path test: a full-song run with a fake provider whose second window answer is valid but does not apply on the merged draft; read the stage report text, then kill after the stage and restart: the kept candidate is listed and nothing is sent again (from MG-4708, 2026-12-28)

## Dependencies

T001 → T002 → (US1: T003 → T004, T005 → T006) and (US2: T007 → T008 → T009, T010 → T011, T011a) → T012 → T013 → T014.
US1 and US2 touch different functions of src/orchestration/parallel_roles.cpp, so they are done in order, not in parallel;
T010/T011 (src/workspace/provider_budget.cpp) may run beside US1.

## Implementation strategy

MVP is US1 (no paid answer lost); US2 joins in the same part.
