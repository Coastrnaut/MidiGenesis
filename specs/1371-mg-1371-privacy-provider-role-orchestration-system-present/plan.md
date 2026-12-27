# Implementation Plan: Tell the model its remaining budget each turn (MG-1371)

**Branch**: `feat/spec-ahead-7` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A new `ToolLoopOptions.budgetNotice`, a function the caller gives (unset by default), makes `runToolLoop` set the text of each results turn to one
line: "Budget: <c> of <N> calls left" plus, when MG-1954's output budget is set, "; about <t> output tokens left" or
"; output tokens left unknown". `c` counts the request that carries the line. The function gets the counts and
returns the text, so the counts come from the loop's own state (iteration, reported output so far), never from the options
alone. Both adapters already send a results turn's text after its tool results.

## Technical Context

**Language**: C++20, mg_core only (`src/ai/provider/toolloop.cpp`, Qt-free).
**Code read** (all opened):
- `include/midigenesis/ai/toolloop.h:66-91` `ToolLoopOptions` (`maxIterations` 1..32, `finalTurnWithoutTools`,
  `outputBudgetTokens`, `minToolCallTokens`), `:105-117` `ToolLoopResult` (`usage`, `transcript`), `:142` `runToolLoop`.
- `src/ai/provider/toolloop.cpp:75-79` (clamped limit, `usageComplete`), `:84-106` `oneCall` (journal `beforeSend`
  gets the request), `:118-134` `budgeted` (MG-1954 `left = outputBudgetTokens - out.usage.outputTokens`), `:139-170`
  the loop, `:192` `ChatTurn results{"user", "", {}, {}}`, `:245-248` the results turn is appended, `:255-262` the
  MG-1101 final turn ("nothing added").
- `src/qt/claude.cpp:90-97`: a user turn's tool_result blocks come first, then its text block when the text is set.
- `src/qt/llm.cpp:525-529`: one "tool" message per result, then a user message when the text is set.
- Callers pass `ToolLoopOptions` through: `include/midigenesis/orchestration/role_tool_session.h:40,77`,
  `include/midigenesis/orchestration/full_song_workflow.h:145,153`. No caller sets the new option.
- Test pattern: `tests/core_standalone/final_turn_check.cpp` (scripted tool-loop providers, Qt-free), registered at
  `tests/core/CMakeLists.txt:2231-2235` as `core.final_turn`.
**Constraints**: no network, no spend; Qt-free; no metric rows; off = byte-identical.

## Constitution Check

- Qt-free core: mg_core only. PASS.
- Replay: off by default; with it on, the line is rebuilt from the saved replies' usage, so a resumed journal sees the
  same request. PASS.
- Privacy and payload: the line adds counts only, no personal or song data, and appears in the payload preview like
  any other request text. PASS.
- MG-1368 cache marks: the line sits only in the newest results turn (the tail), never in the system prompt or the
  declared song-context turn. PASS.
- MG-1367 timing terms: the line uses none of "elapsed", "remaining", "allowance". PASS (conflict 0081.2 settled
  by MG-1367's rule).

## Project Structure

```text
include/midigenesis/ai/toolloop.h         ToolLoopOptions.budgetNotice (function); BudgetNoticeCounts
src/ai/provider/toolloop.cpp              set results.text before req.turns.push_back(results) when the function is set
tests/core_standalone/mg1371_budget_notice_check.cpp   new (Qt-free)
tests/privacy_provider_r7.cmake           registration
```

## Phases

- Phase 0: [research.md](research.md).
- Phase 1: [data-model.md](data-model.md), [contracts/budget-notice.md](contracts/budget-notice.md),
  [quickstart.md](quickstart.md).

## Complexity Tracking

None. About 1.5 hours; no split.
