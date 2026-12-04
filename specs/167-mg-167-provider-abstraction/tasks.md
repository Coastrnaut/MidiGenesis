# Tasks: MG-167 Provider abstraction

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/provider-api.md, quickstart.md
**Tests**: required (constitution §V): tests are written and seen failing before the module exists.

## Phase 1: Setup

- [X] T001 Create `.autonomy/evidence/MG-167/` for the red-phase log and gate evidence
- [X] T002 [P] Create reusable loopback mock `tests/support/mock_http_server.h` (no Q_OBJECT; listens on 127.0.0.1 port 0; configurable status, body, extra headers, silent mode; counts connections and requests; stores last request bytes)

## Phase 2: Foundational tests (red first)

- [X] T003 [P] Write `tests/unit/test_provider_contract.cpp` (links mg_core only) covering: (a) oracle table HTTP status -> kind/retryable: 400 invalid_request/no, 401 authentication/no, 402 spend_limit/no, 403 permission/no, 404 not_found/no, 408 timeout/yes, 413 invalid_request/no, 418 invalid_request/no, 429 rate_limited/yes, 500 server_error/yes, 503 server_error/yes, 504 timeout/yes, 529 overloaded/yes (FR-003, FR-013, SC-002); (b) stop reasons: the seven documented values, an unknown value -> Unknown with raw kept, OpenAI finish_reason mapping (FR-002, FR-012); (c) capabilities of offline (all false, 0), Claude-shaped and local compatible (FR-004); (d) request validation: no turns, maxTokens <= 0, first turn not "user", role not user/assistant, tools without toolUse -> unsupported, outputSchema without structuredOutput -> unsupported, tool name not matching `[A-Za-z0-9_-]{1,64}` -> invalid_request, all with zero scripted calls (FR-005, SC-004); (e) tool call validation: empty id/name, duplicate ids, non-object input -> malformed_response (Edge Cases); (f) Claude-shaped `ScriptedModelProvider` returns text + tool call + usage + stop tool_use + isMock (US1, SC-001); (g) `OfflineProvider` -> failure offline, not retryable, usage not reported (FR-006); (h) `sendWithLocalFallback`: remote fallback refused with zero calls on both; local fallback used after primary failure (FR-010); (i) `planWithModelFallback` with offline/failing provider -> provenance `algorithmic`, note contains the failure kind; with mock -> provenance `mock` (FR-009, FR-014, SC-003); (j) `describeFailure` never contains the request text (Assumptions)
- [X] T004 [P] Write `tests/qt/test_provider_local.cpp` (mg_qtsupport + 127.0.0.1 mock) covering: success with text, model, `usage.prompt_tokens/completion_tokens` -> usage reported; tool_calls with JSON-string arguments -> ToolCall objects; request body contains `tools[0].function.name` and `response_format.json_schema.schema` when requested; capabilities remote=false for loopback and requiresConsent=false; failure table 401/403/404/429 (+ `retry-after: 2` -> 2000 ms)/500/529/garbage body/no choices/bad tool arguments/302 redirect (policy_refused `net.redirect`, target not contacted)/timeout/cancel/offline default (zero connections)/local-only refusal of remote host (policy_refused `net.local_only`); invalid requests (maxTokens 0; empty turns) -> `invalid_request` with zero connections on the mock server (FR-005, FR-008, SC-002, SC-004)
- [X] T005 Configure + build Debug and record the failing output to `.autonomy/evidence/MG-167/red-phase-build.log`

## Phase 3: User Story 1 - One contract for every provider (P1) MVP

- [X] T006 [US1] Implement `include/midigenesis/ai/provider.h`: ProviderKind, ProviderCapabilities, ToolDefinition, ChatTurn, StructuredRequest, ToolCall, StopReason, TokenUsage, FailureKind, ProviderFailure, StructuredResponse, ModelProvider, OfflineProvider, ScriptedModelProvider, ModelPlanProvider, capability factories, helper declarations exactly as in contracts/provider-api.md
- [X] T007 [US1] Implement `src/ai/provider.cpp`: name tables, parse/mapping functions, `validateRequest` (rules quoted from data-model: "turns non-empty; maxTokens > 0; tools require toolUse; outputSchema requires structuredOutput; system requires systemPrompt when non-empty; maxTokens <= capabilities.maxOutputTokens when > 0"), `validateToolCalls`, OfflineProvider, ScriptedModelProvider (validate first; count transport calls only after validation)

## Phase 4: User Story 2 - Typed failures (P1)

- [X] T008 [US2] Implement `failureKindForHttpStatus`, `isRetryable`, `makeFailure`, `describeFailure` in `src/ai/provider.cpp` per research R2
- [X] T009 [US2] Make `OpenAiCompatibleProvider` implement `ModelProvider` in `include/midigenesis/qt/llm.h` / `src/qt/llm.cpp`: policy first (offline -> offline, other -> policy_refused), validation, cancel, body with tools/response_format, response mapping per contract (3xx, >= 400 + retry-after, network, timeout, cancel, size, JSON, tool calls, finish_reason, usage); `complete()` wraps `send()` with `describeFailure`

## Phase 5: User Story 3 - Local fallback preserved, never remote (P1)

- [X] T010 [US3] Implement `ModelPlanProvider`, `sendWithLocalFallback`, `planWithModelFallback` in `src/ai/provider.cpp` (remote fallback refused before any call; note includes failure kind via `describeFailure`)

## Phase 6: User Story 4 - Declared capabilities (P2)

- [X] T011 [US4] `OpenAiCompatibleProvider::capabilities()` derives `remote`/`requiresConsent` from the endpoint host (loopback -> local) and `maxOutputTokens` from config; capability factories for offline/local/Claude in core

## Phase 7: Polish

- [X] T012 Run `test_provider_contract`, `test_provider_local`, `test_llm_client`, `test_ai`, `test_netpolicy` and `governance.*` locally until green; `python -I scripts/threat_check.py` clean (no new transport file)
- [X] T013 Docs: add a "Provider contract (MG-167)" section to `docs/security.md` describing typed failures, offline provider and the no-remote-fallback rule
- [X] T014 Commit `feat(mg-167): ...`; run native gates (Debug, Release, core) on the clean tree via `scripts/run-gates.ps1 -Feature MG-167` with all core steps; record evidence

## Dependencies

T001, T002 -> T003, T004 -> T005 (red) -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 -> T012 -> T013 -> T014.
T003 and T004 edit different files and can be written in parallel.

## Parallel example

T003 (core test) and T004 (Qt test) together after T002.

## Implementation Strategy

MVP = US1 (contract + offline + Claude-shaped mock). US2 and US3 complete the P1 scope; US4 is a
small capability refinement. Every story is validated by its own test slots in the two suites.

## Phase 8: Convergence

- [X] T015 Add an oversize (> 4 MiB) response body case expecting `malformed_response` to `tests/qt/test_provider_local.cpp` `malformedResponses` per Spec Edge Cases (partial)

## Follow-up: declared capabilities (fix 2026-12-03, paper/code mismatch item 19)

- [X] T900 Follow-up note (spec.md/plan.md left unchanged to keep the gated evidence): provider capabilities are declared by the adapter, never probed. Refusals read "this provider does not declare tool use / structured output / system prompt support"; `describeCapabilities` says "(declared, not probed)"; the Models panel and Provider studio label "Declared capabilities"; the serialized key `capabilities` (session audit, provider profile) keeps its name with the documented meaning "declared". No probe was added. Tests: core.provider_ops (declaredCapabilityStep), test_provider_settings::capabilitiesPerProvider; red log .autonomy/evidence/MG-167/fix-provider-policy-red.log
