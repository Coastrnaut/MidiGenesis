# Tasks: A role's tool loop starts no tool round it cannot afford (MG-4554)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/role-loop-budget.md, quickstart.md
**Tests**: required; each red test is seen failing on today's code first.

## Phase 1: Setup

- [X] T001 Register `backlog.mg_4554.ac01` (mg_studio_tests test_composer_session roleWithLittleBudgetAnswersWithoutTools) in tests/qt/CMakeLists.txt beside the `_mg4457` loop, offscreen environment

## Phase 2: User Story 1 - Too little left: the role answers without tools (P1)

- [ ] T002 [US1] Red rows in tests/core_standalone/role_tool_use_check.cpp (core.role_tool_use), scripted provider: (a) maxLoopOutputTokens 40 with a 1024 turn allowance: the one request has no tools, maxTokens 40, the role's answer parsed, provenance toolsWithheld true, truncated 0; (b) a loop that reports 1000 of 1100 after its first tool round: the second request has no tools; (c) a first reply without usage and an ample budget: the next request keeps its tools (FR-005); (c2) withholdOnUnreportedUsage left at its default for the toolloop's own tests: MG-1954 unchanged; the existing row at :330-340 still ends with `budget.tokens` and 1 call; (d) the request without tools keeps the role's answer schema (FR-007); (e) a loop that reaches its turn limit with little left: the final turn's maxTokens is the budget left (Edge Cases)
- [X] T003a [US1] Add `bool withholdOnUnreportedUsage = true;` to `ToolLoopOptions` (include/midigenesis/ai/toolloop.h) and use it in the rule at src/ai/provider/toolloop.cpp:131; the role path sets it false (plan Design 1)
- [X] T003 [US1] Add `bool toolsWithheld = false;` to `Provenance` in include/midigenesis/orchestration/role.h
- [X] T004 [US1] In src/orchestration/roles/role.cpp after the `LoopBudgetGuard` line (:478): `opts.outputBudgetTokens = tokens; opts.minToolCallTokens = req.maxTokens;`; after `tools->run` set `prov.toolsWithheld = r.toolsWithheld`; a loop failure `tool.budget_exhausted` fails the role with `budget.tokens` and the guard's message
- [ ] T005 [US1] Red test roleWithLittleBudgetAnswersWithoutTools in tests/gui/test_composer_session.cpp (MockRemote, :57): a session whose remaining output tokens are below the role's turn allowance: the request carries no tools, the session shows the role's answer, the session record shows the request without tools; close and reopen: nothing is resent

## Phase 3: User Story 2 - Enough left: unchanged (P1)

- [ ] T006 [US2] In tests/core_standalone/role_tool_use_check.cpp add a row that compares the request bytes with an ample budget before and after the change (tools offered on every turn, same maxTokens); all existing rows unchanged (FR-005)

## Phase 4: Polish

- [X] T006a [P] docs/guides/ai-composer.md "Budgets" (:964-968): the sentence of spec FR-008; new CI docs test `docs.mg_4554_budget_text`
- [X] T007 Run `core.role_tool_use`, `backlog.mg_4554.ac01`, the toolloop tests (tests/ai/toolloop_truncated_code_check.cpp) and the orchestration and composer suites of the touched folders

## Dependencies

T001 first; T002 red before T003-T004; T005 after T004; T006 any time after T004.

## Implementation strategy

MVP: US1 in core. Lands with part M on one gate.

## Phase 5: Convergence

- [ ] T008 Close and reopen the composer session in roleWithLittleBudgetAnswersWithoutTools after the role answers: the stored record keeps tools_withheld and nothing is resent, per US1 KILL / T005 (partial)
- [ ] T009 Decide with the lead whether the changed fixture of the "token budget refusal mid-loop" row (5 -> 400 tokens) is accepted under SC-002 or the criterion is reworded, per SC-002 (contradicts)

## Gate 4c review (2026-12-25)

- T002, T005, T006, T008, T009 stay open: converge.md 'Open items' names real gaps (no close-and-reopen in the window test, T002 (e) not reachable on the role path, T006 not a byte comparison, SC-002 fixture change awaits the lead's decision); core.role_tool_use and backlog.mg_4554.ac01 passed in gate 4c.
