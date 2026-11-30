# Implementation Plan: MG-168 Claude Messages API

**Branch**: `main` (spec dir `168-mg-168-claude-messages-api`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/168-mg-168-claude-messages-api/spec.md`

## Summary

Add `mg::qt::ClaudeMessagesProvider`, a MG-167 `ModelProvider` that speaks the official Messages API
(`POST /v1/messages`, `anthropic-version: 2026-10-21`, `Authorization: Bearer`, JSON) with the
user-selected model and a caller-supplied credential source. To keep a single guarded transport
(MG-144 surface allowlist), the HTTP exchange in `src/qt/llm.cpp` is factored into
`guardedPostJson()`, which evaluates the MG-139 policy itself, never follows redirects, enforces the
deadline, polls cancellation and bounds the response size; both the OpenAI-compatible provider and the
Claude adapter use it. Request/response/error mapping follows the official reference verified on
2026-11-30 (research.md).

## Technical Context

**Language/Version**: C++20, MSVC 2022 (/W4 /WX)

**Primary Dependencies**: Qt 6 Core/Network (existing); MG-167 core contract

**Storage**: N/A (credential storage is MG-169)

**Testing**: `tests/qt/test_claude_messages.cpp` against `tests/support/mock_http_server.h` on 127.0.0.1;
historical `test_llm_client`, `test_provider_local`, `test_netpolicy` stay green.

**Target Platform**: Windows x64

**Project Type**: desktop app + Qt service layer

**Performance Goals**: each mock test < 5 s; response bounded at 4 MiB (existing bound)

**Constraints**: no real network, no real key; no second QNetworkAccessManager user; mg_core untouched
except nothing; key never in failure text.

**Scale/Scope**: 2 new source files (claude.h/.cpp), 1 refactor (llm.cpp), 1 test suite.

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native toolchain | no new deps | PASS |
| II Offline core | adapter in mg_qtsupport; policy first; offline default | PASS |
| III Safe optional integrations | single guarded transport; credential via caller; no default model | PASS |
| V Test-first | red phase before implementation; contract tests | PASS |
| VI Honest claims | real call is MG-181, not claimed | PASS |
| VII Privacy | Bearer key only in header; never in failure text; minimal body | PASS |

Post-design re-check: PASS.

## Project Structure

```text
specs/168-mg-168-claude-messages-api/{plan,research,data-model,quickstart,tasks}.md, contracts/claude-adapter.md, checklists/
include/midigenesis/qt/llm.h          # + GuardedHttpRequest/Result, guardedPostJson()
src/qt/llm.cpp                        # guardedPostJson(); OpenAiCompatibleProvider::send uses it
include/midigenesis/qt/claude.h       # NEW ClaudeConfig, ClaudeMessagesProvider, kAnthropicApiVersion
src/qt/claude.cpp                     # NEW request build, response/error parsing (no transport object)
tests/qt/test_claude_messages.cpp     # NEW contract tests
docs/research/source-register.md      # S065/S066 verification note for MG-168
docs/security.md                      # Claude adapter paragraph
```

**Structure Decision**: transport stays in `src/qt/llm.cpp` (already allowlisted for
QNetworkAccessManager in docs/security/threat-register.json); `claude.cpp` contains no network objects.

## Migration

`OpenAiCompatibleProvider::send` behaviour is unchanged (same failure kinds/codes); its tests
(`test_provider_local`, `test_llm_client`) are the regression oracle for the refactor.

## Fixtures and oracles

Hand-written JSON bodies in the test, shaped per the official reference (message object, error
object with `type`, `error.type`, `error.message`, `error.details.error_code`, `request_id`); oracle
tables for stop reasons and error mapping derived independently from the official pages.

## Negative tests

offline default; approved-remote without allowlist; missing credential; missing model; plain-HTTP
remote; redirect; timeout; cancel; malformed bodies; malformed tool_use; non-JSON error body;
`x-should-retry: false`; spend-limit code; key absent from all failure strings.

## Research citations

S065 (Messages reference), S066 (overview/versions), S067 (stop reasons), S069 (tool use), S071
(errors/rate limits), S068 (structured outputs); re-verified 2026-11-30 (research.md).

## Gate

Mock contract tests pass in native Debug and Release; core-only preset passes; `governance.threat_model`
clean with unchanged allowlist; historical suites green. Real call: MG-181 (owner), not claimed.

## Complexity Tracking

None.
