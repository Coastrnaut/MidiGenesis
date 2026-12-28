# Tasks: Every paid parallel-role answer is kept, and budgets count the worst case (MG-4708)

**Input**: `specs/4708-mg-4708-parallel-output-kept/` (spec.md, plan.md, research.md, data-model.md,
contracts/batch-report.md, quickstart.md)

**Tests**: requested by the spec (every FR has a planted-fault test). Targets: `core.parallel_roles_standalone`
(tests/core_standalone/parallel_roles_check.cpp), `core.full_song_standalone` (tests/core_standalone/full_song_check.cpp),
`core.concurrent_realisation` (tests/workspace/concurrent_realisation/concurrent_realisation_check.cpp),
`core.provider_budget_standalone` (tests/core_standalone/provider_budget_check.cpp).

## Phase 1: Setup

- [X] T001 Merge the current integration tip into the feature branch; run the four tests above as the baseline

## Phase 2: Foundational

- [ ] T002 Add `kWorstCaseOutputTokens = 128000` and `worstCaseOutputTokens(const StructuredRequest&, std::optional<std::int64_t> modelMax)` (returns `maxTokens` when > 0, else `modelMax` when known and > 0, else 128000) in include/midigenesis/ai/model_parameters.h and src/ai/provider/model_parameters.cpp; unit cases for the three branches in an existing model-parameters check

## (Moved to MG-4723, lead 2026-12-25: T002-T013 now live in specs/4723-mg-4723-parallel-output-kept-and-budget/tasks.md; the copies below are kept only as the record and are not worked here)

## Phase 3: User Story 1 - A paid answer that cannot join the merged draft is kept (P1) MVP

- [ ] T003 [US1] Case in tests/core_standalone/parallel_roles_check.cpp: `storeJobCandidates = false`, two disjoint-by-footprint jobs where the second patch does not apply on the merged draft → second job `conflict`/`merged_draft` with a non-empty `candidateRecordHash` and the candidate loads; a merged job gets no candidate (FR-001); red first
- [ ] T004 [US1] In src/orchestration/parallel_roles.cpp `:549-556` store the result with `storeIngestedCandidate` (same arguments as `:529-530`) when `jr.candidateRecordHash` is empty, before pushing the job; return the store error on failure
- [ ] T005 [US1] Case in tests/core_standalone/full_song_check.cpp: a window that ends `merged_draft` → the stage report names its candidate (FR-002); and in tests/workspace/concurrent_realisation/concurrent_realisation_check.cpp the arm outcome record carries the candidate id; red first
- [ ] T006 [US1] Carry `candidateRecordHash` into the window records and report of src/orchestration/full_song_workflow.cpp (`:874-878`) and the track outcomes of src/orchestration/concurrent_realisation.cpp (`:221-226, :246-251`); keep `storeJobCandidates = false` there (merged results still live in the merged draft)

## Phase 4: User Story 2 - Budgets reserve the worst case and settle honestly (P1)

- [ ] T007 [US2] Cases in tests/core_standalone/parallel_roles_check.cpp: (a) budget 100000, request `maxTokens = 0` → refused `orch.parallel.budget_tokens`, inner fake sees zero sends (FR-003); (b) request limit 1000, fake reports 5000 output → usage charges the full 5000 output (uncapped), `overreportedTokens == 4000`, and the report JSON has `"overreported_tokens": 4000` (FR-004); (c) with role shares on, the job's share is charged the same uncapped figure; (d) `fingerprintMax = 200000` passed to the `SharedBudgetProvider` constructor makes a no-limit request reserve 200000 output; red first
- [ ] T008 [US2] In include/midigenesis/orchestration/parallel_roles.h add `Ticket::outputLimit`, `SharedBudgetUsage::overreportedTokens` and the optional `SharedBudgetProvider` constructor argument `std::optional<std::int64_t> fingerprintMax = std::nullopt` (after `inputEstimate`); change `settle` to take input and output parts (keep a nullopt "unknown usage" path charging the whole reservation); update the budget JSON writer to emit `overreported_tokens`
- [ ] T009 [US2] In src/orchestration/parallel_roles.cpp `SharedBudgetProvider::send` (`:235`) reserve `inputEstimate_ + worstCaseOutputTokens(req, fingerprintMax_)`; pass input (incl. cache tokens) and output separately to `settle` (`:245-248`); in `SharedBudget::settle` (`:203-213`) charge `input + output` uncapped to usage and to the role share, and add `max(0, output - outputLimit)` to `overreportedTokens`
- [ ] T010 [US2] Case in tests/core_standalone/provider_budget_check.cpp: `PersistentBudgetProvider::reservationFor` on a request with `maxTokens = 0` reserves output tokens equal to the worst case and a cost not lower than those tokens priced (FR-005); red first
- [ ] T011 [US2] In src/workspace/provider_budget.cpp `:815` add the optional constructor argument `std::optional<std::int64_t> fingerprintMax = std::nullopt` (after `prices`, include/midigenesis/workspace/provider_budget.h) and use `worstCaseOutputTokens(req, fingerprintMax_)` and estimate the cost (`:827`) from a copy of the request whose `maxTokens` is that worst case
- [ ] T011a [US2] Case in tests/core_standalone/full_song_check.cpp and tests/workspace/concurrent_realisation/concurrent_realisation_check.cpp: with default options every window request the fake provider receives has `maxTokens` ≥ 1 (4096 by default), so a 100000-token batch budget does not refuse it under the 128000 worst case (FR-006)

## Phase 5: Planted faults and polish

- [ ] T012 Planted faults, one at a time, each restored: T004 removed (T003 red), T006 candidate dropped (T005 red), `max(0, maxTokens)` back in T009 (T007a red), settle charge capped at the limit (T007b red), overreport count dropped (T007b red), `max(0, maxTokens)` back in T011 (T010 red), a window request with `maxTokens = 0` (T011a red); record outcomes in the commit message
- [ ] T013 Name the golden-state changes before the part joins: any golden full-song or concurrent report holding a `merged_draft` window (candidate id) and every report with the budget block (`overreported_tokens: 0`); update them in the part's own commit
- [ ] T014 Targeted tests per cycle-time rule 2: the four tests above, `ctest -R "^core\.(parallel|full_song|concurrent|provider_budget|batch_campaign)"`, and `ctest --preset agent-ninja-product` because tests/ changed — Lead 2026-12-25: the agent skips `agent-ninja-product`; the joiner's check and the batch gate run the product guards. The box stays open until the gate log exists.
- [ ] T015 Part user-path test: a full-song run with a fake provider whose second window answer is valid but does not apply on the merged draft; read the stage report text, then kill after the stage and restart: the kept candidate is listed and nothing is sent again

## Dependencies

T001 → T002 → (T003 → T004 → T005 → T006) and (T007 → T008 → T009), (T010 → T011 → T011a) → T012 → T013 → T014 → T015.

## Parallel opportunities

US1 (parallel_roles conflict branch, workflow reports) and T010-T011 (provider_budget.cpp) touch disjoint files [P];
T007-T009 share parallel_roles.cpp with T004 and follow it.

## Implementation strategy

MVP is US1 (no paid answer lost). US2 joins in the same part.

## Phase 8: User Story 3 - The paid answer of a tool turn whose record fails is kept (MG-4708's one part)

- [ ] T021 [US3] Cases in tests/core_standalone/role_loop_resume_check.cpp (MG-4708 block): first write fails and second works (answer used, 1 send, one answered record); first write stored though reported failed (read back, one answered record); both fail (toolloop.record, answer and tokens kept, 1 send, none stored)
- [ ] T022 [US3] In src/workspace/durable_tool_loop.cpp `afterResponse`: read back (`answeredOnRecord`) and write once more; the crash seam is not retried
- [ ] T023 [US3] In src/ai/provider/toolloop.cpp and include/midigenesis/ai/toolloop.h: keep the answer in `ToolLoopResult::unrecordedAnswer` and count its usage when the journal refuses it
- [ ] T024 Plants (C:/GIT/MidiGenesis-tmp/spec-handover/mg-4708/plant-tool-turn.md): no second write → scenario 1 red; no read-back → scenario 2 red; use not counted → scenario 3 red; each restored green
- [ ] T025 Targeted tests: `ctest -R "core\.role_tool_loop_resume|core\.resume_routing|core\.run_trace"` and the studio resume suites (test_composer_resume_run, test_mg4735_one_count, test_run_controls_stop_sends)

- [ ] T026 FR-007 read-back: a failed read writes nothing (src/workspace/durable_tool_loop.cpp); case StoredThenReadsFail in core.role_tool_loop_resume
- [ ] T027 Title, scope, FR-007 and SC-005 say what is built (again 2026-12-28, ruling 497); checklists/tool-turn.md for the judge
- Moved to MG-5292 (ruling 497, 2026-12-28), was T028: Show the lost answer: DurableRoleLoopConfig::onLostAnswer (src/orchestration/durable_role_loops.cpp), ComposerSessionService::lostAnswerText and the panel's box with Copy and Save to file (src/gui/composer_session.cpp, as MG-4448's saveAnswerToFile); case "4708 shown" in core.role_tool_loop_resume; window case TestComposerSession::lostAnswerShownWithSave; plant: no hand-off -> red
- [ ] T029 T002-T013 moved to specs/4723-mg-4723-parallel-output-kept-and-budget/tasks.md (2026-12-26, file present; a move, no build evidence claimed)
- [ ] T030 When the store can't be read after a lost record either, `runDurableToolLoop` still gives the paid answer back with toolloop.record instead of only the store's error (src/workspace/durable_tool_loop.cpp); case StoredThenReadsFail in core.role_tool_loop_resume

## How to go on (2026-12-27)

See "How to go on" in the tasks of MG-4707: these ids are one part.
