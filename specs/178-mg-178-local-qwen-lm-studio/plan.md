# Implementation Plan: MG-178 Local Qwen / LM Studio

**Branch**: `main` (spec dir `178-mg-178-local-qwen-lm-studio`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/178-mg-178-local-qwen-lm-studio/spec.md`

## Summary

Qt service layer only (the composition core is untouched):

- `GuardedHttpRequest` gains `method` ("POST" default, "GET" for listing) so model discovery uses
  the single guarded transport (`guardedPostJson`; no second transport, no new network object file).
- `LlmEndpointConfig` gains trailing fields (aggregate initialisers keep working): `contextTokens`,
  `supportsTools`, `supportsStructuredOutput`, `apiToken` (secret source, on demand) and `resolver`
  (DNS hook for the existing MG-170 checks; tests inject one).
- `OpenAiCompatibleProvider::send`: capabilities follow the support flags (unsupported tools/schemas
  refused before sending by the existing `validateRequest`); timeout above 15 min refused; empty model
  refused (`compatible.model_missing`); configured context exceeded -> `context_exhausted`
  (`context.exceeds_configured`) before sending; bearer token header when a token exists; failure text
  scrubbed with `redactSecrets`.
- New `include/midigenesis/qt/localserver.h` / `src/qt/localserver.cpp`: `lmStudioPreset()` (example
  address `http://127.0.0.1:1234/v1`, 5 min timeout, no model), `configFromPreset()`,
  `validateEndpointConfig()`, `listCompatibleModels()` (GET `<base>/models`, same policy/consent/token
  rules, max 500 ids), `compatibleTokenTarget()`, `makeCompatibleTokenSource()`.
- Docs: LM Studio section in `docs/guides/provider-operations.md` (setup steps, model selection
  example naming the owner's model only as an example, real-model validation = MG-181).

## Technical Context

**Language/Version**: C++20, MSVC 2022 (/W4 /WX) | **Primary Dependencies**: Qt 6 Core/Network (existing)
**Storage**: token in Windows Credential Manager (existing MG-169 store) | **Testing**: `tests/qt/test_local_compatible.cpp` (127.0.0.1 mock, in-memory credential store, injected resolver)
**Target Platform**: Windows x64 | **Constraints**: no LM Studio needed, no model download, no hardcoded model id, no remote connection
**Scale/Scope**: 2 new files, edits to `llm.h`/`llm.cpp`, 1 new test suite, docs

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| II Offline core | Qt layer only; core untouched | PASS |
| III Safe integrations | loopback HTTP only locally; remote = approved mode + HTTPS/allowlist + consent + DNS checks; single transport; no downloads | PASS |
| V Test-first | red log before `localserver.h` | PASS |
| VI Honest claims | mocks only; real local model run is MG-181 (owner) | PASS |
| VII Secrets | token in Credential Manager, redacted from failures, never in settings | PASS |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/qt/localserver.h   # NEW
src/qt/localserver.cpp                 # NEW
include/midigenesis/qt/llm.h           # GuardedHttpRequest::method; LlmEndpointConfig trailing fields
src/qt/llm.cpp                         # GET support; send() checks, token, context limit
tests/qt/test_local_compatible.cpp     # NEW
docs/guides/provider-operations.md     # LM Studio section
```

## Migration

Additive fields at the end of `LlmEndpointConfig` (existing brace initialisers unaffected); defaults
keep previous behaviour (tools and structured output supported, no context check, no token). New
refusal: a request with neither a request model nor a configured model is refused before sending
(previously sent with an empty model, which no server accepts).

## Fixtures and oracles

Mock `/v1/models` bodies in the OpenAI list shape (`{"object":"list","data":[{"id":...}]}`, synthetic
ids), request-line and header inspection on the mock, connection counters, injected resolver returning
a private address, an unused port for "no server running".

## Negative tests

offline (0 connections, list and chat); no server (typed network failure); 401 with token echoed
(redacted); malformed list; >500 ids truncated; context exceeded; tools/schema unsupported; empty
model; timeout out of range; local-only + remote URL; plain HTTP remote; not allowlisted; no consent;
allowlisted name resolving private.

## Research citations

S078 (LM Studio OpenAI compatibility: endpoints, example base URL), plus LM Studio pages verified
2026-11-30 (authentication, server settings, structured output, tool use) recorded in research.md.

## Gate

`test_local_compatible`, `test_provider_local`, `test_llm_client`, `test_consent`, `test_endpoint_policy`,
`test_netpolicy`, `test_resilience_http`, `test_budget_http`; Debug/Release; core-only build unaffected
(`core.provider_ops`).

## Complexity Tracking

None.
