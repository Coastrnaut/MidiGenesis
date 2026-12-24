# Implementation Plan: A role's tool loop starts no tool round it cannot afford (MG-4554)

**Branch**: `spec/t1-parts` (part M) | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

## Summary

In the role tool path (`src/orchestration/roles/role.cpp:475-482`) set `opts.outputBudgetTokens = tokens` and `opts.minToolCallTokens = req.maxTokens`
(the turn allowance after the provider's cap), so MG-1954's rule withholds tools below one turn. Map the loop's `tool.budget_exhausted` to the role's
`budget.tokens` failure and record `toolsWithheld` in the role's provenance.

## Technical Context

**Language/Version**: C++20, mg_core (orchestration), Qt-free. **Dependencies**: none new. **Storage**: none new (provenance gains one flag).
**Testing**: `core.role_tool_use` new rows (scripted provider); `backlog.mg_4554.ac01` (test_composer_session, offscreen, MockRemote).
**Constraints**: byte-identical requests when the budget is ample; the factory and the Claude Code route untouched; the studio's paid API role sends change by design (spec Q5).

## Constitution Check

- Money: fewer paid tokens wasted, no new spend. PASS. Qt-free core: role.cpp is mg_core; no Qt. PASS. No resend or switch. PASS.

## Design

1. role.cpp after `LoopBudgetGuard guard(...)`: `opts.outputBudgetTokens = tokens; opts.minToolCallTokens = req.maxTokens;
   opts.withholdOnUnreportedUsage = false;`. The new `ToolLoopOptions` field (default true, so every other caller keeps MG-1954 as built) makes the rule at
   src/ai/provider/toolloop.cpp:131 (`!usageComplete || left < min`) read `left < min` only; a reply without usage then keeps the tools (spec FR-005).
2. The guard stays as the second line of defence (its refusal and cap are unchanged).
3. After `tools->run(...)`: if `r.toolsWithheld`, set `prov.toolsWithheld = true` (new field in `Provenance`, include/midigenesis/orchestration/role.h);
   if the loop's failure code is `tool.budget_exhausted`, the role fails with `budget.tokens` and the guard's message.
4. `RoleToolSession::run` passes `opts` through unchanged (role_tool_session.h:77); the durable loop keeps `loop` as given (durable_tool_loop.h:60).

5. Public page: docs/guides/ai-composer.md "Budgets" (:964-968) gains the sentence of spec FR-008; `docs.mg_4554_budget_text` (new, CI docs).

## Code places (from the spec's gap)

The role tool path: src/orchestration/roles/role.cpp:475-482 computes `tokens` and gives them only to `LoopBudgetGuard` (:48-100: refusal `budget.tokens`
at :78, cap at :82). MG-1954's `ToolLoopOptions::outputBudgetTokens` and `minToolCallTokens` (include/midigenesis/ai/toolloop.h:80-87) are read only in
src/ai/provider/toolloop.cpp (:119-131, the unreported-usage rule at :131). The loop limit: `ProviderBudget::maxLoopOutputTokens`
(include/midigenesis/orchestration/role.h:59).

## Same place, other ids

MG-611, MG-1954, MG-1101, MG-1141, MG-832, MG-4207.

## Project Structure

```text
src/orchestration/roles/role.cpp                     options set, code mapped, provenance flag
include/midigenesis/orchestration/role.h             Provenance::toolsWithheld
tests/core_standalone/role_tool_use_check.cpp        new rows (40 left; run out after one round; unreported usage)
tests/gui/test_composer_session.cpp, tests/qt/CMakeLists.txt   roleWithLittleBudgetAnswersWithoutTools, backlog.mg_4554.ac01
```

## Complexity Tracking

None.
