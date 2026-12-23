# Tasks: Cut-off tool arguments get their own code; tools withheld when the output budget is too small (MG-1954)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/failure-codes.md, quickstart.md
**Tests**: requested by the spec (FR-009: `ai.toolloop_truncated_code`, planted revert).

## Phase 1: Setup

- [x] T001 Add `RESUME.md` to specs/1954-mg-1954-mcp-and-role-tools-system-interact/ (done, next step, commands)

## Phase 2: Foundational

- [x] T002 Declare `toolArgumentsFailure(StopReason, malformedCode, malformedMessage, tool, httpStatus)`, the options
  `outputBudgetTokens` (int64, default 0 = off) and `minToolCallTokens` (int64, default 0), the result flag
  `toolsWithheld` (default false) and the new codes in the code list comment of include/midigenesis/ai/toolloop.h
- [x] T003 Implement `toolArgumentsFailure` in src/ai/provider/toolloop.cpp: MaxTokens or ContextWindowExceeded ->
  `tool.arguments_truncated` (LimitExceeded, not retryable, message names the output limit and the tool when known);
  any other stop -> the caller's malformed code and message unchanged

## Phase 3: User Story 1 - cut-off argument named as cut off (P1)

**Independent test**: scripted replies at the output limit with cut tool calls give `tool.arguments_truncated` on every route.

- [x] T004 [US1] Loop: a MaxTokens / ContextWindowExceeded reply with tool calls fails `tool.arguments_truncated`, no
  handler runs; without tool calls it keeps `tool.truncated` in src/ai/provider/toolloop.cpp
- [x] T005 [US1] Streamed route (named minimal edit): record an unparseable tool input at `content_block_stop` and decide
  the code in `result()` through `toolArgumentsFailure`; an incomplete stream keeps `stream.malformed`, in
  src/ai/provider/stream.cpp and include/midigenesis/ai/stream.h
- [x] T006 [US1] Compatible route (named minimal edit): the argument parse site calls `toolArgumentsFailure` with the
  reply's finish reason in src/qt/llm.cpp
- [x] T007 [P] [US1] QtTest case `cutToolArgumentsAreTruncated` (loopback MockHttpServer, finish "length" vs "stop") in
  tests/qt/test_local_compatible.cpp

## Phase 4: User Story 2 - tools withheld when the budget is too small (P1)

**Independent test**: with a budget and minimum call size, the request after a large reply has 0 tools and a capped limit.

- [x] T008 [US2] Budget rules in src/ai/provider/toolloop.cpp: before each send (final turn included) left = budget -
  reported output tokens; left <= 0 -> `tool.budget_exhausted` before the journal or provider; left < min or usage
  unreported (sticky) -> request without tools, one "tools withheld" event (numbers only), `toolsWithheld` = true;
  maxTokens = min(own, left); a tool call in reply to a no-tools request -> `tool.unknown`; no budget -> unchanged

## Phase 5: User Story 3 - records count the new code as truncated (P2)

- [x] T009 [P] [US3] Map `tool.arguments_truncated` to "truncated" in src/orchestration/fullsong_records.cpp and to the
  truncated fallback in src/orchestration/roles/role.cpp

## Phase 6: Test and polish

- [x] T010 Check program tests/ai/toolloop_truncated_code_check.cpp covering FR-001..FR-008 (classifier, stream bytes,
  loop, budget, record classes) with a planted run that reverts the classifier and must be caught; prints
  "toolloop_truncated_code_check: OK"
- [x] T011 Register `ai.toolloop_truncated_code` (mg_core_tests program) in tests/core/CMakeLists.txt; add the reviewed
  honesty entry in tests/r6/end_user_paths/honesty-reasons.json and the core-step dropped row if the core filter drops it
- [x] T012 Build, run quickstart.md's tests (new test, tool loop, local compatible, stream, role suites); record results
  in RESUME.md
- [x] T013 Remove RESUME.md (last commit of the id)

## Dependencies

T002 -> T003 -> {T004, T005, T006, T008}; T009 independent; T010 after T004..T009; T011 with T010; T012 after T011.
Stories US1 and US2 share toolloop.cpp, so they run in order; T007 and T009 can run in parallel.

## Implementation Strategy

MVP = US1 (the named AC failure). Then US2, US3, the check program and the build.
