# Implementation Plan: MG-174 Strict tool use

**Branch**: `main` (spec dir `174-mg-174-strict-tool-use`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/174-mg-174-strict-tool-use/spec.md`

## Summary

Provider contract (`include/midigenesis/ai/provider.h`, `src/ai/provider.cpp`, core): `ToolResult` and
`ChatTurn::toolCalls` / `ChatTurn::toolResults`; `validateRequest` enforces roles and exact call/result
pairing. New Qt-free module `include/midigenesis/ai/toolloop.h` / `src/ai/toolloop.cpp`: `ClientTool`,
`ToolOutcome`, `ToolLoopOptions`, `ToolLoopEvent`, `ToolLoopResult`, `runToolLoop()` (local definition checks
reusing MG-173 `checkProviderSchema`; whole-turn checks for ids, unknown tools and per-turn count;
per-call input validation with MG-173 `validateJsonSchema`; documented stop-reason handling; bounds;
correlation ids; transcript and summed usage). Adapters: `buildMessagesBody` serialises assistant
`tool_use` blocks and user `tool_result` blocks (results first, `is_error`), `strict` on tools (already
MG-168); the OpenAI-compatible adapter serialises assistant `tool_calls` and `tool` messages. Test
support: `MockHttpServer` gains a response queue for multi-turn exchanges. Threat T06's planned MG-174
mitigation becomes implemented.

## Technical Context

**Language/Version**: C++20, MSVC 2022 (/W4 /WX) | **Primary Dependencies**: MG-167 contract, MG-173 schema validator/subset checker, MG-168 Claude adapter
**Storage**: none | **Testing**: `tests/unit/test_tool_loop.cpp` (scripted providers), `tests/qt/test_tool_use_claude.cpp` (Claude bodies at a 127.0.0.1 mock with a response queue)
**Target Platform**: Windows x64 | **Constraints**: core stays Qt/network-free; single transport; no real network; MCP/tool registry not touched
**Scale/Scope**: 2 new core files, contract and adapter edits, mock-server queue, 2 new test suites, threat register, docs

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| II Offline core | loop and contract in mg_core, no Qt or network | PASS |
| III Safe integrations | only offered tools run; inputs validated; bounded loop; no new transport | PASS |
| IV Bounded inputs | per-turn calls, iterations, result size bounded; typed failures | PASS |
| V Test-first | red-phase log | PASS |
| VI Honest claims | scripted providers are mocks; real behaviour MG-181 | PASS |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/ai/provider.h, src/ai/provider.cpp   # ToolResult, ChatTurn tool fields, validation
include/midigenesis/ai/toolloop.h, src/ai/toolloop.cpp   # NEW
src/qt/claude.cpp, src/qt/llm.cpp                        # tool turns on the wire
tests/support/mock_http_server.h                         # response queue (bodies)
tests/unit/test_tool_loop.cpp, tests/qt/test_tool_use_claude.cpp   # NEW
docs/security/threat-register.json, docs/security/threat-model.md, docs/security.md
```

## Migration

`ChatTurn` gains two defaulted members; existing brace initialisers `{"user", "text"}` stay valid. Historical
tests (`test_provider_contract`, `test_claude_messages`, `test_llm_client`, `test_consent`) must stay green.

## Fixtures and oracles

Scripted responses (documented `tool_use` shape); hand-written Claude JSON bodies for the mock queue;
oracle: handler invocation log and provider call counts; raw request bodies at the mock.

## Negative tests

unknown tool (mixed with a known one); reused/empty id; 9 calls in a turn; invalid input x3; unsupported
schema; 21 strict tools; missing handler; provider without tool support; max_tokens, context exceeded,
refusal, unknown stop, end_turn with calls, tool_use without calls; loop limit; provider failure mid-loop;
invalid conversations in `validateRequest`.

## Research citations

Official tool-use pages fetched 2026-11-30 (research.md): handle tool calls, strict tool use, stop reasons,
structured outputs limits (20 strict tools, 24 optional, 16 union).

## Gate

`test_tool_loop`, `test_tool_use_claude`, historical provider/Claude/LLM/consent/structured suites, native
Debug/Release and core gates; `governance.threat_model` clean with T06 updated.

## Complexity Tracking

None.
