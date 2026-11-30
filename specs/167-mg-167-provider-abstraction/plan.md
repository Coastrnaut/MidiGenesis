# Implementation Plan: MG-167 Provider abstraction

**Branch**: `main` (spec dir `167-mg-167-provider-abstraction`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/167-mg-167-provider-abstraction/spec.md`

## Summary

Introduce a provider contract (`mg::ai::ModelProvider`) in the network-free core: declared
capabilities, structured request/response, tool definitions and tool calls, token usage, normalised
stop reasons and typed failures with a retryable flag. Ship two core providers (offline, scripted
mock that can be Claude-shaped) and an adapter to the historical `PlanProvider` interface so the
existing algorithmic fallback (`planWithFallback`) keeps working. In the Qt service layer the
existing loopback/allowlisted OpenAI-compatible transport (`OpenAiCompatibleProvider`) implements the
new contract (tools, structured output, usage, typed failures) while its MG-139 policy check stays
the first step and its historical `complete()` behaviour is preserved. A fallback chain refuses any
remote fallback provider.

## Technical Context

**Language/Version**: C++20, MSVC 2022 (/W4 /WX), CMake presets

**Primary Dependencies**: core: none beyond `mg::Json`/`mg::Result`; service layer: Qt 6 Core/Network (existing)

**Storage**: N/A (no persistence in this feature)

**Testing**: QtTest suites: `tests/unit/test_provider_contract.cpp` (links mg_core only) and
`tests/qt/test_provider_local.cpp` (mg_qtsupport against a 127.0.0.1 mock HTTP server); historical
`test_llm_client`, `test_ai`, `test_netpolicy` must keep passing unchanged.

**Target Platform**: Windows x64 native

**Project Type**: desktop application + library (mg_core) + Qt service layer (mg_qtsupport)

**Performance Goals**: contract handling is in-memory; each mock-server test completes in < 5 s

**Constraints**: core stays Qt/network-free (CTest governance.architecture, core-only preset);
offline default; no real network calls or API keys in tests; no new transport file (QNetworkAccessManager
remains only in `src/qt/llm.cpp`, so the MG-144 surface allowlist is unchanged).

**Scale/Scope**: ~2 new source files, 2 new test suites, 1 shared test-support header

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native Windows toolchain | MSVC/CMake presets only; no new dependencies | PASS |
| II Local-first, offline, deterministic core | contract in core has no I/O; offline provider is default; fallback is algorithmic | PASS |
| III Modular engines, safe optional integrations | transports stay in mg_qtsupport; remote fallback refused; MG-139 policy first | PASS |
| IV Verified MIDI correctness | no MIDI changes; plan fallback still validated by existing planner | PASS |
| V Test-first, evidence-backed | red phase recorded before implementation; native Debug/Release/core gates | PASS |
| VI Honest quality, no unsupported claims | mock outputs flagged `isMock`, provenance `mock`; no real-model claims (MG-181 separate) | PASS |
| VII Provenance, privacy, license | failure messages exclude prompts and secrets; no copied material | PASS |

Post-design re-check: PASS (no violations; Complexity Tracking empty).

## Project Structure

### Documentation (this feature)

```text
specs/167-mg-167-provider-abstraction/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/provider-api.md
├── checklists/requirements.md, checklists/provider.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/provider.h      # NEW core contract (Qt-free)
src/ai/provider.cpp                    # NEW offline + scripted providers, adapters, mappings
include/midigenesis/qt/llm.h           # OpenAiCompatibleProvider also implements ModelProvider
src/qt/llm.cpp                         # send(): tools, response_format, usage, typed failures
tests/support/mock_http_server.h       # NEW reusable 127.0.0.1 mock (no Q_OBJECT; lambdas only)
tests/unit/test_provider_contract.cpp  # NEW core contract tests (Claude-shaped mock, offline, fallback)
tests/qt/test_provider_local.cpp       # NEW local compatible provider vs mock server
docs/security/threat-register.json     # unchanged (no mitigation owned by MG-167)
```

**Structure Decision**: contract types in `mg_core` (src/ai is a core module), transport in
`mg_qtsupport`; tests follow the existing unit/qt globbing in `tests/CMakeLists.txt` (no CMake edit).

## Migration

- `PlanProvider` stays; `ModelPlanProvider` adapts any `ModelProvider` to it, so `requestPlan`,
  `planWithFallback`, critic and phrase paths are unchanged.
- `OpenAiCompatibleProvider::complete()` becomes a thin wrapper over `send()`; its error strings
  keep the substrings asserted by historical tests (`net.offline`, `net.local_only`, `timeout`,
  `cancel`, `500`) and gain a `[kind]` prefix.
- HTTP 3xx (redirects are never followed, MG-139) becomes an explicit `policy_refused`/`net.redirect`
  failure instead of a JSON parse failure.

## Fixtures and oracles

- Independent oracle tables written in the tests: HTTP status -> failure kind/retryable (from S071),
  stop-reason strings -> enum (from S067), OpenAI `finish_reason` -> enum.
- Mock server bodies are hand-written JSON in the tests (no recorded third-party data).

## Negative tests

offline default zero connections; unsupported tools => zero connections; invalid request (no turns,
max tokens 0) => zero connections; remote fallback refused without calling either provider;
malformed tool-call arguments; duplicate tool ids; unknown stop reason; garbage body; oversize body;
timeout; cancellation; redirect.

## Research citations

S065-S067, S069, S071 (Anthropic Messages, versions, stop reasons, tool use, errors), S078 (LM Studio
OpenAI compatibility). See [research.md](research.md).

## Gate

Mock tests for Claude-shaped, local compatible and offline providers pass in native Debug and
Release; core-only preset passes; all historical tests pass; `governance.threat_model` and
`governance.architecture` pass.

## Complexity Tracking

None.
