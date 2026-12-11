# Tasks: MG-1207 CLI stream-json parser

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/stream-record.md
**Tests**: required by the spec (fixture tests, all mocks).

## Phase 1: Setup

- [ ] T001 Add stream fixtures (tool_use, no_stop_reason, max_turns, max_budget, exec_error, usage_limit, error_other, truncated, malformed, model_swap, void_tools, void_plugins, void_mcp, void_hook, no_init, api_key_source, aux_models) in tests/fixtures/claude_cli/

## Phase 2: Foundational

- [ ] T002 Declare CliExpectations, CliStreamRecord, parseCliStream and streamRecordJson in include/midigenesis/ai/claude_cli.h

## Phase 3: User Story 1 - finished stream to response (P1)

**Independent test**: success.jsonl parses to text, usage 120/8, cost 0.0012, version 0.0.0-fake.

- [ ] T003 [US1] Write success, tool-call and inferred-stop-reason cases in tests/qt/test_claude_cli_stream.cpp
- [ ] T004 [US1] Implement line reading, init/assistant/result extraction, usage preference (FR-009) and stop-reason fallback (FR-007) in src/ai/provider/claude_cli_stream.cpp

## Phase 4: User Story 2 - error endings (P1)

- [ ] T005 [US2] Add cases for max_turns, max_budget, execution_error, usage_limit, error_result in tests/qt/test_claude_cli_stream.cpp
- [ ] T006 [US2] Implement the FR-008 mapping and usage-limit phrases in src/ai/provider/claude_cli_stream.cpp

## Phase 5: User Story 3 - broken and non-isolated streams (P1)

- [ ] T007 [US3] Add cases for truncated, empty, malformed (no line text in message), model swap, each void rule, no_init, api_key_source and precedence (FR-013) in tests/qt/test_claude_cli_stream.cpp
- [ ] T008 [US3] Implement void rules (FR-003), auth source and model rules (FR-004) and precedence (FR-013) in src/ai/provider/claude_cli_stream.cpp

## Phase 6: Polish

- [ ] T009 Implement streamRecordJson (schema mg.claude_cli.stream_record/1) and a privacy case (no thinking or malformed text in JSON) plus a 1 MiB timing case (SC-004) in src/ai/provider/claude_cli_stream.cpp and tests/qt/test_claude_cli_stream.cpp
- [ ] T010 Build through the build token and run `^test_claude_cli_stream$` through the test token

## Dependencies

T001, T002 before stories; US1 before US2/US3 (shared source); T009 after T004; T010 last.
Parallel: T001 and T002 [different files].

## Strategy

MVP is US1; US2 and US3 complete the failure surface the provider (MG-1208) depends on.
