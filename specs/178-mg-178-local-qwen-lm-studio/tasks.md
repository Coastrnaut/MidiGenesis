# Tasks: MG-178 Local Qwen / LM Studio

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/localserver-api.md, quickstart.md
**Tests**: required (constitution §V): written and seen failing before `localserver.h` exists.

## Phase 1: Setup

- [X] T001 Create `.autonomy/evidence/MG-178/` for the red-phase log and feature-check evidence

## Phase 2: Foundational tests (red first)

- [X] T002 Write `tests/qt/test_local_compatible.cpp` against 127.0.0.1 `MockHttpServer`, an in-memory `CredentialStore` and injected resolvers: (US1) `lmStudioPresetHasNoModel` (baseUrl `http://127.0.0.1:1234/v1`, model empty, timeout 300000, LocalOnly) (FR-003, FR-007, SC-005); `listsModelsInServerOrder` (GET request line `GET /v1/models`, ids [a,b], no Authorization header, no consent) (FR-002, SC-001); `modelListEdgeCases` (empty list ok, not JSON -> malformed, 401 -> authentication, 600 ids -> 500 + truncated) (FR-002); `chatUsesSelectedModel` (body model == selected; empty model -> `compatible.model_missing`, 0 connections) (FR-003); `offlineMakesZeroConnections` (list and chat) (US1/AC4); `noServerRunningIsTyped` (unused port -> network failure within the timeout, list and chat) (SC-004); `tokenIsSentAndRedacted` (Bearer header; 401 echoing the token -> message without it) (FR-004); `tokenTargetAndSource` (`MidiGenesis/compatible-token/127.0.0.1:1234`) (FR-004a); (US2) `configRangesAreValidated` (timeouts 0, 500, 7 200 000 rejected; 1 000 and 900 000 accepted; maxTokens 0 rejected; context < 0 rejected; maxTokens >= context rejected) (FR-005, SC-003); `contextLimitRefusedBeforeSending` (FR-006); `unsupportedToolsAndSchemaRefused` (FR-006); `structuredOutputAndToolsAreSent` (response_format json_schema, tools) (US2/AC3); `timeoutAboveMaximumRefusedAtSend`; (US3) `remotePolicyRefusalsMakeNoConnection` (local-only + remote, plain HTTP remote, not allowlisted, no consent for chat and list, allowlisted name resolving to 10.0.0.5) (FR-008, SC-002)
- [X] T003 Build Debug and record the failing output to `.autonomy/evidence/MG-178/red-phase-build.log`

## Phase 3: User Story 1 - LM Studio on this computer (P1) MVP

- [X] T004 [US1] `include/midigenesis/qt/llm.h` / `src/qt/llm.cpp`: `GuardedHttpRequest::method` ("POST" default, "GET" without body) in `guardedPostJson`; trailing `LlmEndpointConfig` fields `contextTokens`, `supportsTools`, `supportsStructuredOutput`, `apiToken` (`SecretSource`), `resolver` (FR-002, FR-004, FR-005)
- [X] T005 [US1] `OpenAiCompatibleProvider::send`: model-missing refusal after consent; bearer token header; `redactSecrets` on failure text; resolver passed to the transport (FR-003, FR-004)
- [X] T006 [US1] Create `include/midigenesis/qt/localserver.h` / `src/qt/localserver.cpp`: `lmStudioPreset`, `configFromPreset`, `listCompatibleModels` (policy, consent, token, GET `<base>/models`, timeout min(timeout, 30 000), "max 500" ids, typed failures), `compatibleTokenTarget`, `makeCompatibleTokenSource` (FR-002, FR-004a, FR-007)

## Phase 4: User Story 2 - Large local model (P1)

- [X] T007 [US2] `validateEndpointConfig` ("1 000..900 000 ms", "maxTokens > 0", "contextTokens >= 0", "maxTokens < contextTokens when set"); capabilities follow the support flags; send refuses timeout > 900 000 and estimate + maxTokens > contextTokens as `context.exceeds_configured` before sending (FR-005, FR-006)

## Phase 5: User Story 3 - Approved remote backend (P2)

- [X] T008 [US3] Ensure listing applies the same policy/consent/DNS checks as chat (shared preflight in `src/qt/localserver.cpp` / `llm.cpp`) (FR-008)

## Phase 6: Polish

- [X] T009 [P] Docs: LM Studio section in `docs/guides/provider-operations.md` (setup, model list, settings for a large model, token, remote rules; the owner's planned model only as an example; real run = MG-181)
- [X] T010 Feature check: Debug + Release builds, Release ctest of the gate set, core-only build + `core.provider_ops`; save `.autonomy/evidence/MG-178/feature-check.log`
- [X] T011 Commit `feat(mg-178): ...`

## Dependencies

T001 -> T002 -> T003 (red) -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011.

## Parallel example

T009 (docs) can be written while T007/T008 are built.

## Implementation Strategy

MVP = US1 (list + chat against a local server). US2 adds large-model settings; US3 proves the
remote rules for this provider.

## Phase 7: Convergence (lead observation of a real local reasoning model, 2026-11-30)

- [X] T012 Label non-chat models in the model list (`ModelListResult::entries` with chat flag and note, `chatModels` filtered; embedding ids/types excluded from chat selection) per FR-002, US1/AC1 (partial)
- [X] T013 Parse only `message.content` (never `reasoning_content`) and record `usage.completion_tokens_details.reasoning_tokens` in `TokenUsage::reasoningTokens`; the MG-176 ledger shows reasoning tokens (already inside output tokens) separately; reasoning text is never returned, logged or persisted per FR-002, FR-006 (missing)
- [X] T014 Treat a `max_tokens`/`length` stop with no answer text and no tool call as a typed `limit_exceeded` `response.truncated` failure (not a parse error) with an output-limit hint, in `normalizeResponse` (both adapters) per FR-006 (missing)
- [X] T015 Tests: `test_local_compatible::nonChatModelsAreLabeled`, `reasoningContentIsNeverParsed`, `truncatedBeforeAnswerIsTyped`, `test_resilience::truncatedBeforeAnyAnswerIsTyped`; docs note that reasoning models spend output tokens on hidden reasoning; rerun the MG-178 feature check per SC-006 (missing)
