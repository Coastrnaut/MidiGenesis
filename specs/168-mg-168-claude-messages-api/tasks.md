# Tasks: MG-168 Claude Messages API

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/claude-adapter.md, quickstart.md
**Tests**: required (constitution §V): contract tests written and seen failing before the adapter exists.

## Phase 1: Setup

- [X] T001 Create `.autonomy/evidence/MG-168/` for the red-phase log and gate evidence

## Phase 2: Foundational tests (red first)

- [X] T002 Write `tests/qt/test_claude_messages.cpp` using `tests/support/mock_http_server.h` and fake key `test-key-not-real-0000`, local-only mode: (a) request contract: path `POST /v1/messages`, header `anthropic-version: 2026-10-21`, `authorization: Bearer test-key-not-real-0000`, no `x-api-key`, `content-type: application/json`; body has `model` (selected id), `max_tokens`, `messages[0]` `{role:user, content:[{type:text,text}]}`, `system`, `tools[0]` `{name, description, input_schema, strict}`, `output_config.format.type == "json_schema"` when a schema is given; body has no `temperature`, `top_p`, `top_k`, `stream` (FR-002, FR-003, SC-001); (b) golden success with text + tool_use + thinking blocks -> text concatenated (thinking ignored), tool call parsed, usage four counters, model, request id from `request-id` header (FR-004); (c) golden stop reasons: the seven documented values and one unknown value (SC-002); refusal -> failure `refusal`, not retryable, message names the category, no text (FR-007); (d) error table (SC-003): 400 invalid_request_error, 401 authentication_error, 402 billing_error -> spend_limit, 403 permission_error, 404 not_found_error, 413 request_too_large -> invalid_request, 429 rate_limit_error + `retry-after: 7` -> rate_limited/7000 ms/retryable, 429 + `enforced_spend_limit_reached` -> spend_limit/not retryable, 500 api_error -> server_error/retryable, 500 + `x-should-retry: false` -> not retryable, 504 timeout_error -> timeout, 529 overloaded_error -> overloaded/retryable, non-JSON error body -> status-only kind; request id kept from the body `request_id` (FR-005); (e) zero-connection refusals (SC-004): default offline, approved-remote without allowlist for `https://api.anthropic.com`, missing credential (source returns nullopt and whitespace), missing model; (f) policy-level HTTPS rule: approved-remote with `api.anthropic.com` allowlisted accepts `https://api.anthropic.com/v1/messages` and refuses `http://api.anthropic.com/v1/messages` (evaluateEndpoint only, no request); (g) malformed success bodies (not JSON, type not message, no content array, tool_use without id, tool_use input not object) -> malformed_response; (h) redirect refused, timeout, cancel; (i) the fake key string never appears in any failure description in the suite (SC-005, FR-008); (j) capabilities: kind claude, remote, credential and consent required, maxOutputTokens = config
- [X] T003 Build Debug and record the failing output to `.autonomy/evidence/MG-168/red-phase-build.log`

## Phase 3: User Story 1 - Ask Claude through the official API (P1) MVP

- [X] T004 [US1] Factor the HTTP exchange of `src/qt/llm.cpp` into `guardedPostJson(const GuardedHttpRequest&, const std::atomic<bool>& cancel)` declared in `include/midigenesis/qt/llm.h` (policy evaluated inside; ManualRedirectPolicy; transfer timeout + deadline; 25 ms cancel poll; response bounded at 4 MiB; lower-case response header map); make `OpenAiCompatibleProvider::send` use it with unchanged behaviour (FR-010, FR-011)
- [X] T005 [US1] Create `include/midigenesis/qt/claude.h` and `src/qt/claude.cpp`: `kAnthropicApiVersion = "2026-10-21"`, `kAnthropicApiBase`, `CredentialSource`, `ClaudeConfig` (model required, no default; "empty/whitespace key counts as missing"), `buildMessagesBody`, `parseMessagesResponse`, `ClaudeMessagesProvider` with the check order in contracts/claude-adapter.md (FR-001..FR-004, FR-006, FR-009)

## Phase 4: User Story 2 - Typed errors (P1)

- [X] T006 [US2] Implement `parseMessagesError` in `src/qt/claude.cpp` per research R5 (status + error.type + details.error_code + `retry-after` + `x-should-retry`; message `error.type: error.message` truncated to 300 chars; request id) (FR-005)

## Phase 5: User Story 3 - Nothing leaves without configuration (P1)

- [X] T007 [US3] Ensure `ClaudeMessagesProvider::send` refuses offline/policy/model/credential/cancel before calling `guardedPostJson`, and that no failure message includes the key (FR-006, FR-008)

## Phase 6: User Story 4 - Stop reasons handled honestly (P2)

- [X] T008 [US4] Map `stop_reason` via `parseStopReason`; `refusal` -> failure `refusal` with `stop_details.category`; other stop reasons returned with the response (FR-007)

## Phase 7: Polish

- [X] T009 Run `test_claude_messages`, `test_provider_local`, `test_llm_client`, `test_netpolicy`, `test_provider_contract`; `python -I scripts/threat_check.py` clean with the allowlist unchanged
- [X] T010 Docs: Claude adapter paragraph in `docs/security.md`; MG-168 re-verification record (2026-11-30, auth header and version) in `specs/168-mg-168-claude-messages-api/research.md` (the source register markdown is generated and drift-checked by `governance.research_register`, so it is not hand-edited)
- [X] T011 Commit `feat(mg-168): ...`; run native gates on the clean tree via `scripts/run-gates.ps1 -Feature MG-168` (Debug, Release, core); record evidence; real call stays MG-181

## Dependencies

T001 -> T002 -> T003 (red) -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011.

## Parallel example

T006 and T008 touch different functions of the same file; run sequentially. T010 docs can be written in parallel with T009.

## Implementation Strategy

MVP = US1 (request contract + success parsing). US2/US3 complete the P1 safety scope; US4 hardens
stop-reason handling.

## Phase 8: Convergence

- [X] T012 Scrub the credential value from every failure message and request id returned by `ClaudeMessagesProvider::send` in `src/qt/claude.cpp` and add a server-echo case to `tests/qt/test_claude_messages.cpp` per FR-008/SC-005 (partial)
