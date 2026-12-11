# Implementation Plan: Final turn without tools at the tool-loop limit

**Branch**: `round8/mg-1078-1101-paidroute` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

1. `include/midigenesis/ai/toolloop.h`: `ToolLoopOptions::finalTurnWithoutTools = false`; `ToolLoopResult` gains
   `bool limitReached`, `FinalTurn finalTurn` (`None`, `Answered`, `Invalid`, `Refused`, `NotSent`) and
   `std::string finalTurnReason`. New code `tool.final_turn_invalid` in the codes comment.
2. `src/ai/toolloop.cpp`: where the loop now returns `tool.loop_limit`, when the option is set build `final = req`
   with `final.tools.clear()` (everything else unchanged) and run it through the same per-iteration path with
   iteration `maxIterations + 1` (journal `savedResponse` / `beforeSend` / `afterResponse`; spy and provider counters
   as usual). Classify the reply: EndTurn text (schema-valid when `outputSchema` is set) -> success; tool use block or
   ToolUse stop -> invalid `tool_call`; MaxTokens -> `truncated`; Refusal -> `refusal`; schema failure or empty text ->
   `malformed`; provider failure -> its own code with `finalTurn = Invalid`. A journal refusal before the send ->
   `finalTurn = Refused`, failure = the journal's (budget or uncertain) code. Never loops again.
   Refactor: extract the existing "one provider call with journal hooks" block into a local lambda used by both the
   loop body and the final turn, so behaviour with the option off is byte-identical.
3. `src/mcp/studio/studio_toolsafety_limits.cpp`: `loop()` helper sets the option for `never_ends` / `repeat_call`;
   their scripts gain a 7th reply (text) or keep 6 tool replies (invalid case) and the expected counts become
   limit + 1 provider calls; new script `final_turn_tool_call` keeps the invalid path covered.
4. `src/cli/studio_toolsafety_inject.cpp`: map `tool.final_turn_invalid` to "budget" like `tool.loop_limit`.
5. `src/mcp/studio/studio_roles.cpp`: `opts.finalTurnWithoutTools = true`; events report `final_turn`.
6. Tests: new `tests/core_standalone/final_turn_check.cpp` (mg_core_tests, links mg_ai; ScriptedModelProvider + a
   counting spy provider + an in-memory journal with a reserve stub) registered as `core.final_turn` in
   tests/core/CMakeLists.txt: cases (1)-(5) of the plan, limit 1 edge, option off unchanged (compares the result and
   transcript to the pre-change behaviour recorded in the test as constants).

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_ai (Qt-free), mg_mcp | **Testing**: core.final_turn,
core.role_tool_use, toolsafety limits tests (`cli.studio.toolsafety*`), e34/e36 recorded-fixture tests unchanged
**Target Platform**: Windows x64 record, Linux, macOS | **Constraints**: Qt-free core; option off = byte identical;
no provider contact | **Scale/Scope**: ~3 h

## Constitution Check

| Principle | Status |
|-----------|--------|
| II Qt-free core (toolloop in mg_ai, test in mg_core_tests) | PASS |
| III Safe integrations (one bounded extra request, reserved and journaled; no resend; no fallback) | PASS |
| V Evidence (spy counts, recorded fixtures unchanged) | PASS |

Post-design: PASS.

## Project Structure

```text
include/midigenesis/ai/toolloop.h, src/ai/toolloop.cpp
src/mcp/studio/studio_toolsafety_limits.cpp, src/cli/studio_toolsafety_inject.cpp, src/mcp/studio/studio_roles.cpp
tests/core_standalone/final_turn_check.cpp, tests/core/CMakeLists.txt
```

## Complexity Tracking

None.
