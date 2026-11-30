# Research: MG-167 Provider abstraction

All Technical Context items were known; no NEEDS CLARIFICATION remained. Sources are the MG-140
register entries (docs/research/source-register.md), re-read on 2026-11-30 for this feature, plus
the official Claude API pages fetched on 2026-11-30 (see MG-168 research for the full verification).

## R1 Stop reasons

- Decision: enum {end_turn, max_tokens, stop_sequence, tool_use, pause_turn, refusal,
  model_context_window_exceeded} + Unknown (raw string kept) + None (no response).
- Rationale: S067 and the Messages reference (https://platform.claude.com/docs/en/api/messages/create,
  fetched 2026-11-30) list exactly these seven; the versioning page says enum variants can be added
  within a version, so Unknown is mandatory.
- OpenAI-compatible `finish_reason` mapping (S078 conventions): stop->end_turn, length->max_tokens,
  tool_calls/function_call->tool_use, content_filter->refusal, other->unknown.
- Alternatives: free-text stop reason (rejected: untestable branching).

## R2 Failure taxonomy and retryability

- Decision: kinds offline, policy_refused, consent_required, credential_missing, invalid_request,
  authentication, permission, not_found, rate_limited, spend_limit, overloaded, server_error, timeout,
  cancelled, network, malformed_response, refusal, unsupported, remote_fallback_refused,
  limit_exceeded. HTTP mapping: 400/413/other 4xx -> invalid_request, 401 -> authentication,
  402 -> spend_limit (billing), 403 -> permission, 404 -> not_found, 408 -> timeout, 429 -> rate_limited,
  504 -> timeout, 529 -> overloaded, other 5xx -> server_error.
- Retryable: rate_limited, overloaded, server_error, timeout, network.
- Rationale: S071 (https://platform.claude.com/docs/en/api/errors, fetched 2026-11-30): typed error
  bodies, 429 with retry-after, spend-cap 429 identified by `error.details.error_code`
  `enforced_spend_limit_reached` (provider-specific detection is MG-168), 529 overloaded, 504 timeout.
- Alternatives: reuse HTTP status only (rejected: offline/consent/policy have no status).

## R3 Usage

- Decision: input, output, cache_creation, cache_read counts + `reported` flag.
- Rationale: Messages reference response `usage` fields (input_tokens, output_tokens,
  cache_creation_input_tokens, cache_read_input_tokens); OpenAI-compatible `usage.prompt_tokens`
  and `usage.completion_tokens` (S078 convention). Missing usage must not be read as zero.

## R4 Tool calls and structured output

- Decision: tool definition = name, description, JSON-Schema input, strict flag (default true per
  S069 decision); tool call = id, name, JSON object input. Validation: non-empty name, unique ids,
  object input. Local provider sends OpenAI `tools[].function` and `response_format` json_schema (S078).
- Alternatives: string tool input (rejected: S069/claude-api guidance says parse JSON, never match strings).

## R5 Placement

- Decision: contract in mg_core (`src/ai`), transports in mg_qtsupport. Rationale: constitution II/III,
  CTest governance.architecture, core-only preset must compile the contract.

## R6 Fallback

- Decision: keep `planWithFallback` (algorithmic) as the fallback; a provider-to-provider fallback is
  only allowed when the fallback declares `remote = false`. Rationale: CLAUDE.md hard rule "no silent
  remote fallback"; threat T09.
