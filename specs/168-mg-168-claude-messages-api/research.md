# Research: MG-168 Claude Messages API

Official Anthropic documentation re-verified on **2026-11-30** (living documents; re-verify at
MG-181/MG-298). Fetched pages (Markdown form of the platform docs):

| Page | URL | What was verified |
|---|---|---|
| API overview | https://platform.claude.com/docs/en/api/overview.md | Base `https://api.anthropic.com`; `POST /v1/messages`; headers table: `Authorization: Bearer <token>` (required unless `x-api-key` set), `x-api-key` "Legacy fallback for Authorization, still supported", `anthropic-version` required (example `2026-10-21`), `content-type: application/json`, `anthropic-workspace-id` (required with an API key not scoped to a workspace, optional otherwise; corrected in lead review 2026-11-30 - see spec Assumptions scope limit); response headers `request-id`, `anthropic-organization-id`, `anthropic-workspace-id`; request size limit 128 MB for Messages (413 `request_too_large`). |
| API versions | https://platform.claude.com/docs/en/api/versioning.md | "you must send an `anthropic-version` request header", example `2026-10-21`; version history lists `2026-10-21` (latest; removes `temperature`, `top_p`, `top_k` - any of them returns 400 on every model) and `2023-06-01`; enum-like output values may gain new variants within a version. |
| Create a Message | https://platform.claude.com/docs/en/api/messages/create.md | Required body: `model`, `messages`, `max_tokens`; optional `system`, `tools` (`name`, `description`, `input_schema`, `strict`), `tool_choice`, `output_config` (`effort`, `format` json_schema), `stream`, `thinking`, `metadata`, `stop_sequences`, ... . Response: `id`, `type: "message"`, `role: "assistant"`, `model`, `content[]` (text, tool_use, thinking, ...), `stop_reason` (end_turn, max_tokens, stop_sequence, tool_use, pause_turn, refusal, model_context_window_exceeded), `stop_sequence`, `stop_details` (refusal only), `usage` (`input_tokens`, `output_tokens`, `cache_creation_input_tokens`, `cache_read_input_tokens`, ...). The reference page marks `anthropic-version` as optional, conflicting with the overview/versioning pages (already noted in S065); we always send it. |
| Errors | https://platform.claude.com/docs/en/api/errors.md | 400 invalid_request_error (also user-set spend limits), 401 authentication_error, 402 billing_error, 403 permission_error, 404 not_found_error, 409 conflict_error, 413 request_too_large, 429 rate_limit_error (tier spend cap has no retry-after; Messages adds `error.details.error_code: "enforced_spend_limit_reached"`), 500 api_error, 504 timeout_error, 529 overloaded_error; body `{"type":"error","error":{"type","message"},"request_id"}`; honour `x-should-retry` and `retry-after`. |

Also consulted: the `claude-api` skill reference (cached 2026-11-03) for the raw-HTTP shape and the
2026-10-21 migration note; it agrees with the pages above.

## R1 Authentication header

- Decision: send `Authorization: Bearer <key>` only.
- Rationale: overview marks it primary; one header (S066 decision "one auth header").
- Alternatives: `x-api-key` (legacy fallback, still supported) - rejected as primary; kept as a
  documented fallback note only.

## R2 Version pin

- Decision: `kAnthropicApiVersion = "2026-10-21"`, one constant, header contract-tested; no
  `temperature`/`top_p`/`top_k` in the body.

## R3 Body

- Decision: `{"model", "max_tokens", "messages":[{"role","content":[{"type":"text","text"}]}], "system"?,
  "tools"?:[{"name","description","input_schema","strict"}], "output_config"?:{"format":{"type":"json_schema","schema"}}}`.
  `stream` omitted (non-streaming; streaming is MG-175).

## R4 Response parsing

- Decision: concatenate `text` blocks; `tool_use` -> ToolCall; ignore other block types; usage four
  counters; request id from `request-id` header, else body `request_id`; `refusal` -> failure kind
  refusal with `stop_details.category`.

## R5 Error mapping

- Decision: kind from HTTP status (MG-167 table) refined by `error.type` (`overloaded_error` ->
  overloaded, `timeout_error` -> timeout, `rate_limit_error` + `enforced_spend_limit_reached` ->
  spend_limit, `billing_error` -> spend_limit); `x-should-retry: true|false` overrides retryable;
  `retry-after` seconds -> ms (capped at 1 h); message = `error.type: error.message` truncated to 300
  chars; request id kept.

## R6 Transport reuse

- Decision: factor `guardedPostJson()` out of `src/qt/llm.cpp`; Claude adapter calls it. Keeps the
  MG-144 surface allowlist unchanged (one QNetworkAccessManager file).
