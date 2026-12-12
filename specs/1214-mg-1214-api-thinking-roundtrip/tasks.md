# Tasks: API thinking blocks kept between tool turns (MG-1214)

**Input**: specs/1214-mg-1214-api-thinking-roundtrip/ (spec, plan, research, data-model, contracts/preserved-blocks.md)
**Tests**: requested (spec acceptance scenarios); written before the code they cover.

## Phase 1: Setup

- [X] T001 Add the synthetic recorded fixtures (shape from the Messages API documentation, labelled synthetic) in tests/fixtures/mg1214/: `message_thinking_tool_use.json` (thinking + text + tool_use, stop tool_use), `message_redacted.json` (redacted_thinking + tool_use), `message_end.json` (thinking + text, end_turn), `stream_thinking_tool_use.sse.txt` (the same answer as SSE events)

## Phase 2: Foundational

- [X] T002 Add `std::vector<Json> contentBlocks` to `StructuredResponse` and `ChatTurn` in include/midigenesis/ai/provider.h ("empty unless the answer had a thinking or redacted_thinking block"; never serialised by audit or journal code)

## Phase 3: User Story 1 - thinking sent back unchanged (P1)

**Independent test**: replay T001's fixture through the tool loop and inspect the second request body.

- [X] T003 [US1] Write test cases `replayKeepsBlocks`, `redactedKept`, `pauseTurnKeepsThinking`, `finalTurnKeepsThinking`, `inconsistentTurnPutsThinkingFirst` in tests/qt/test_api_thinking_roundtrip.cpp (scripted provider answers parsed by parseMessagesResponse; bodies by buildMessagesBody)
- [X] T004 [US1] parseMessagesResponse keeps the ordered thinking, redacted_thinking, text and tool_use blocks when any thinking block exists, cleared on refusal and malformed answers, in src/qt/claude.cpp
- [X] T005 [US1] buildMessagesBody sends a consistent assistant turn's blocks verbatim and an inconsistent one thinking-first (FR-004, FR-005) in src/qt/claude.cpp
- [X] T006 [US1] runToolLoop copies `r.contentBlocks` onto the assistant turn for tool_use, pause_turn, end_turn and the MG-1101 final turn in src/ai/provider/toolloop.cpp

## Phase 4: User Story 2 - byte identity (P1)

- [X] T007 [US2] Test case `noThinkingBodiesByteIdentical` (bodies for turns without blocks equal the pre-MG-1214 expected bytes stored as fixture `tests/fixtures/mg1214/body_no_thinking.json`) and `noThinkingParseKeepsNoBlocks` in tests/qt/test_api_thinking_roundtrip.cpp

## Phase 5: User Story 3 - stream parity (P2)

- [X] T008 [US3] Test case `streamMatchesMessage` (MessageStreamAccumulator over the SSE fixture equals the non-streamed blocks) and `streamThinkingBound` (stream.too_large) in tests/qt/test_api_thinking_roundtrip.cpp
- [X] T009 [US3] MessageStreamAccumulator assembles thinking (thinking_delta, signature_delta) and redacted_thinking blocks and fills `contentBlocks` in src/ai/provider/stream.cpp and include/midigenesis/ai/stream.h

## Phase 6: User Story 4 - privacy (P2)

- [X] T010 [US4] Test case `plantedThinkingNeverSurfaces` (loop text, event notes, failure message and partialText hold no planted thinking string) in tests/qt/test_api_thinking_roundtrip.cpp

## Phase 7: Polish

- [X] T011 Build Release through the build token and run `test_api_thinking_roundtrip`, `test_claude_messages`, the stream and tool loop tests, and `^(governance|docs)\.` through the test token
- [X] T012 Record results and any divergence in specs/1214-mg-1214-api-thinking-roundtrip/quickstart.md

## Dependencies

T001 → T003/T007/T008; T002 → T004..T006, T009; US1 before US2 checks; US3, US4 independent after T002.
Parallel: T001 with T002; T008 with T003 (same file, so sequential edits in practice).

## Implementation strategy

MVP is US1 (the bug). US2 guards evidence; US3 and US4 follow in the same build.
