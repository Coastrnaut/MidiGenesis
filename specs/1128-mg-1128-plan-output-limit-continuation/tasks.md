# Tasks: Plan stage output limit, bounded continuation and single stop code

**Input**: `specs/1128-mg-1128-plan-output-limit-continuation/` (plan, spec, research, data-model, contracts/aisong-record.md, quickstart)
**Tests**: requested by the spec (A1-A4 mock, L1-L2 live under a cap); each test is written before its code.
**Start rule**: after the experiments end; never on the frozen build or bin-root. Builds and tests only through the
build and test tokens.

## Phase 1: Setup

- [X] T001 Merge main into the feature branch and confirm the planner and runner lines named in plan.md still match (src/orchestration/llm_song_plan.cpp, tests/tools/real_validation.cpp)

## Phase 2: Foundational

- [X] T002 Add `kMaxLlmPlanContinuationTurns = 1` and a `continuationTurns` field (0 or 1) to PlanProvenance in include/midigenesis/orchestration/llm_song_plan.h (Qt-free)

## Phase 3: User Story 1 - The plan call has its own output limit (P1)

- [X] T003 [US1] Write A1 tests: planner requests (first, repair, continuation) carry the plan limit, in tests/core_standalone/llm_song_plan_check.cpp; runner mock and dry run price plan requests with `--plan-max-tokens` and role requests with `--max-tokens`, in tests/qt/test_real_validation_*.cpp (mock-only file)
- [X] T004 [US1] In tests/tools/real_validation.cpp set the `--plan-max-tokens` default to 16000 for claude and the role limit for local, capped at the model's known limit; refuse a larger value before any send with the existing capability refusal; use it for every plan request and the dry-run plan count `1 + continuation + repair`
- [X] T005 [US1] Pass the plan limit to repair and continuation requests in src/orchestration/llm_song_plan.cpp (never `cb.maxTokens`); the planner takes the limit from its caller, so the studio keeps passing its derived plan limit with no studio change (FR-001)

## Phase 4: User Story 2 - One bounded continuation (P1)

- [X] T006 [US2] Write A2/A3 planner tests in tests/core_standalone/llm_song_plan_check.cpp: max_tokens with text then completion gives a proposed plan after 2 sends; a second max_tokens stop gives `provider.max_tokens` with no third send; a max_tokens stop with no text gives `provider.max_tokens` and no continuation; a repair request never gets a continuation; a check failure after joining uses the single repair turn
- [X] T007 [US2] Implement the continuation step in src/orchestration/llm_song_plan.cpp: record the request digest before hand-out, send the conversation so far (cut-off reply as the model turn) plus one fixed continue turn, join the texts, run the normal plan check, count `continuationTurns`
- [X] T008 [US2] Write A3 runner tests (mock) in tests/qt/test_real_validation_*.cpp: reserve shortfall gives 0 continuation sends and one `budget.tokens` code; a sent-unanswered continuation is `uncertain` and gets 0 resends across a resume through the checkpoint
- [X] T009 [US2] In tests/tools/real_validation.cpp reserve the continuation's worst case (input with margin plus plan limit at the output price) before its send; refuse on shortfall with `budget.tokens`; keep the existing ReplayProvider rule that a sent request without an answer is never resent; send only to the same consented provider and model

## Phase 5: User Story 3 - Single stop code and observability (P2)

- [X] T010 [US3] Write A4 tests in tests/qt/test_real_validation_*.cpp: scripted stops (max_tokens with and without text, refusal, pause_turn, context window, reserve shortfall) each give exactly one code in the outcome, result.json and log; result.json has `"schema": "mg.real.aisong/1"`, `plan_max_tokens`, `plan_continuations` (0|1), `budget_tokens_refusals`, `role_loops[]` {role, turns, outcome (success|<code>)}, `wire.results[].role` (`plan` or role name) and `wire.results[].max_tokens`
- [X] T011 [US3] Map the empty-text max-token case to `provider.max_tokens` for plan calls in src/orchestration/llm_song_plan.cpp (no `response.truncated` for plan calls; role calls unchanged, MG-1141)
- [X] T012 [US3] Add the result.json fields and the `budget.tokens` counter in tests/tools/real_validation.cpp; log each stop code once; keep every existing field unchanged

## Phase 6: Polish

- [ ] T013 Build Release and run the targeted tests through the tokens: `llm_song_plan`, `real_validation`, `^(governance|docs)\.`, and the orchestration and CLI areas touched
- [X] T014 L1-L2 live runs only under an owner-approved cap (L1 raised plan limit, L2 a live continuation); without a cap record both as not run in the feature evidence (2026-12-12: no cap approved for this feature; L1 and L2 recorded not run)
- [X] T015 Tell research the new result.json fields and schema id for the rulings-35 readers (message, no research file edits) (named in the slot agent's hand-back to the lead for relay: schema, plan_max_tokens, plan_continuations, budget_tokens_refusals, role_loops, wire role and max_tokens)

## Dependencies

T002 before US1-US3; US1 before US2 (the continuation carries the plan limit); US3 independent of US2 except T010's continuation count; Polish last.

## Parallel examples

T003 and T006 (different test files); T011 and T012 (different source files).

## Implementation strategy

MVP: US1 (separate limit) - it alone removes most b6 losses when the limit is raised. Then US2, then US3 (may split
into its own id at implement if the estimate passes ~3 h). Commit after each task.

## Phase 7: Convergence

- [ ] T016 State in contracts/aisong-record.md that the plan outcome and result.json carry the single plan code while the wire log result line keeps the provider's own transport code (`response.truncated` for an empty cut), so readers count plan stops from result.json per FR-007 (partial)
