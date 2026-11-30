# Tasks: MG-174 Strict tool use

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/tool-loop-api.md, quickstart.md
**Tests**: required (constitution §V): tests written and seen failing before `toolloop.h` and the contract change exist.

## Phase 1: Setup

- [X] T001 Create `.autonomy/evidence/MG-174/` for the red-phase log and gate evidence
- [X] T002 Add a response queue (`QList<QByteArray> bodies`, popped per request, falling back to `body`) to `tests/support/mock_http_server.h` for multi-turn exchanges

## Phase 2: Foundational tests (red first)

- [X] T003 [P] Write `tests/unit/test_tool_loop.cpp` (scripted providers, test tools `get_key` and `suggest_chord`): multiTurnSequence (3 calls, 3 handlers in order, ids correlated, usage summed, transcript, same tools each request, strict) (US1, SC-001); unknownToolIsRefused (known + unknown in one turn: 0 handlers, 1 call, `tool.unknown`) (US2, SC-002); invalidInputGetsErrorResultThenRecovers and tooManyInvalidInputsStop ("up to 2 per loop") (US3, FR-006); toolErrorsAreReportedWithIsError; correlationIdsAreChecked (reused id -> `tool.bad_id`; generated ids distinct) (FR-009); loopIsBounded ("maxIterations" 3 -> 3 calls `tool.loop_limit`; 9 calls in a turn -> `tool.too_many_calls`) (FR-008); stopReasons (max_tokens, context exceeded, refusal, unknown, end_turn with calls, tool_use without calls -> 1 call, 0 handlers; stop_sequence ok) (FR-007, SC-003); pauseTurnResendsAssistantContent; definitionsAreValidatedLocally (duplicate, unsupported schema, 21 strict tools, missing handler, no tool support -> 0 calls) (FR-003, SC-004); providerFailurePropagates; requestValidationOfToolTurns (FR-001)
- [X] T004 [P] Write `tests/qt/test_tool_use_claude.cpp`: Claude adapter at a 127.0.0.1 `MockHttpServer` with a queue of two hand-written documented responses (tool_use, then end_turn): loop succeeds; second request body has the assistant turn with the `tool_use` block (same id/name/input) and a user turn whose first block is `tool_result` with matching `tool_use_id`; tools carry `"strict": true`; an `is_error` result is serialised (SC-005); OpenAI-compatible body maps the same turns to `tool_calls` and `tool` messages
- [X] T005 Build Debug and record the failing output to `.autonomy/evidence/MG-174/red-phase-build.log`

## Phase 3: Contract (blocking for all stories)

- [X] T006 Add `ToolResult` and `ChatTurn::toolCalls` / `ChatTurn::toolResults` to `include/midigenesis/ai/provider.h`; enforce roles and exact call/result pairing in `validateRequest` (`src/ai/provider.cpp`) (FR-001)

## Phase 4: User Story 1 - Multi-turn tool use (P1) MVP

- [X] T007 [US1] Create `include/midigenesis/ai/toolloop.h` / `src/ai/toolloop.cpp`: `runToolLoop` with documented tool_use handling, transcript, summed usage, correlation ids (FR-007, FR-009)
- [X] T008 [US1] Serialise tool turns in `buildMessagesBody` (`src/qt/claude.cpp`: tool_result first with `is_error`, tool_use echoed) and in `OpenAiCompatibleProvider::send` (`src/qt/llm.cpp`: `tool_calls`, `tool` messages) (FR-002)

## Phase 5: User Story 2 - Unknown tool refusal (P1)

- [X] T009 [US2] Whole-turn checks before any handler: ids non-empty and unique across the conversation, tool offered, per-turn count (default 8) (FR-004, FR-005)

## Phase 6: User Story 3 - Validated inputs (P1)

- [X] T010 [US3] Local definition checks (unique names, handlers, `checkProviderSchema`, "20 strict tools", "24 optional", "16 union-typed" across strict schemas) and per-call `validateJsonSchema` with is_error results, "maxInvalidInputs = 2" (FR-003, FR-004, FR-006)

## Phase 7: User Story 4 - Stop reasons and bounds (P2)

- [X] T011 [US4] Stop reasons (end_turn, stop_sequence, tool_use, pause_turn, max_tokens, context exceeded, refusal, unknown) and bounds ("maxIterations = 8" clamped 1..32, "maxResultChars = 16000") (FR-007, FR-008)

## Phase 8: Polish

- [X] T012 Flip T06 "Strict tool-use validation of every tool call against its schema" in `docs/security/threat-register.json` to implemented citing `test_tool_loop` / `test_tool_use_claude` slots; regenerate `docs/security/threat-model.md`; threat check clean
- [X] T013 Docs: tool-use paragraph in `docs/security.md`
- [X] T014 Run `test_tool_loop`, `test_tool_use_claude`, `test_provider_contract`, `test_claude_messages`, `test_llm_client`, `test_consent`, `test_structured`, `test_structured_claude` until green
- [X] T015 Commit `feat(mg-174): ...`; native gates (Debug, Release, core) on the clean tree; record evidence

## Dependencies

T001, T002 -> T003, T004 -> T005 (red) -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 -> T012 -> T013 -> T014 -> T015.

## Parallel example

T003 (core tests) and T004 (Qt wire tests) are different files.

## Implementation Strategy

MVP = contract + US1 loop. US2 and US3 are the safety properties of the acceptance; US4 bounds spend.

## Phase 9: Convergence

- [X] T016 Add `test_tool_loop::resultsAreClipped` (a handler returning 20000 characters is sent back clipped to `maxResultChars`, UTF-8 safe, with a small custom limit) per FR-008 (partial)
