# Implementation Plan: A role's tool loop starts no tool round it cannot afford (MG-4554)

**Branch**: `spec/t1-parts` (part M) | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

## Summary

In the role tool path (`src/orchestration/roles/role.cpp:475-482`) set `opts.outputBudgetTokens = tokens` and `opts.minToolCallTokens = req.maxTokens`
(the turn allowance after the provider's cap), so MG-1954's rule withholds tools below one turn. Map the loop's `tool.budget_exhausted` to the role's
`budget.tokens` failure and record `toolsWithheld` in the role's provenance.

## Technical Context

**Language/Version**: C++20, mg_core (orchestration), Qt-free. **Dependencies**: none new. **Storage**: none new (provenance gains one flag).
**Testing**: `core.role_tool_use` new rows (scripted provider); `backlog.mg_4554.ac01` (test_composer_session, offscreen, MockRemote).
**Constraints**: byte-identical requests when the budget is ample; no paid route touched.

## Constitution Check

- Money: fewer paid tokens wasted, no new spend. PASS. Qt-free core: role.cpp is mg_core; no Qt. PASS. No resend or switch. PASS.

## Design

1. role.cpp after `LoopBudgetGuard guard(...)`: `opts.outputBudgetTokens = tokens; opts.minToolCallTokens = req.maxTokens;`.
2. The guard stays as the second line of defence (its refusal and cap are unchanged).
3. After `tools->run(...)`: if `r.toolsWithheld`, set `prov.toolsWithheld = true` (new field in `Provenance`, include/midigenesis/orchestration/role.h);
   if the loop's failure code is `tool.budget_exhausted`, the role fails with `budget.tokens` and the guard's message.
4. `RoleToolSession::run` passes `opts` through unchanged (role_tool_session.h:77); the durable loop keeps `loop` as given (durable_tool_loop.h:60).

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
