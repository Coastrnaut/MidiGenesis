# Research: MG-177 Provider resilience

Official documentation re-verified on **2026-11-30** (Markdown form of the platform docs). Register
ids: S071 (errors; rate limits), S067 (stop reasons), S078 (LM Studio OpenAI compatibility).

| Page | URL | Facts relied on (as read 2026-11-30) |
|---|---|---|
| Errors | https://platform.claude.com/docs/en/api/errors.md | 400 `invalid_request_error` (also returned when an organization or workspace spend limit you set is reached); 401 `authentication_error` (malformed, revoked or expired key); 402 `billing_error`; 403 `permission_error`; 404 `not_found_error`; 409 `conflict_error`; 413 `request_too_large`; 429 `rate_limit_error` (rate limit, tier spend cap, Claude Code workspace limit, ramp limit); 500 `api_error` ("Retry only if the response's `x-should-retry` header isn't `false`"); 504 `timeout_error` (also returned with other statuses, e.g. 500); 529 `overloaded_error`. Error body `{"type":"error","error":{"type","message"},"request_id"}`. SDK retry: follows `x-should-retry` when present; otherwise retries connection errors, timeouts, 408, 409, 429 and >= 500; waits `retry-after` when present, otherwise exponential backoff from 0.5 to 8 seconds. "Without the SDK, follow `x-should-retry` and `retry-after` in your own code and use backoff and a retry limit." |
| Rate limits | https://platform.claude.com/docs/en/api/rate-limits.md | User-set spend limit: HTTP 400 `invalid_request_error`, message starts "You have reached your specified API usage limits" or "You have reached your specified workspace API usage limits". Tier spend cap: 429 `rate_limit_error`, no `retry-after`, `error.details.error_code` `enforced_spend_limit_reached`. Ramp limit: 429 `rate_limit_error`, `error_code` `ramp_limit_exceeded`, wait at least `retry-after`. |
| Messages / stop reasons | https://platform.claude.com/docs/en/api/messages/create.md (S065/S067, verified for MG-168 the same day) | `stop_reason` values include `refusal` and `model_context_window_exceeded`. |
| LM Studio OpenAI compatibility | https://lmstudio.ai/docs/developer/openai-compat | Endpoints `GET /v1/models`, `POST /v1/chat/completions`, `POST /v1/responses`, `POST /v1/embeddings`, `POST /v1/completions`; examples use `http://localhost:1234/v1`. The page does not document the error body format; MidiGenesis therefore reads the common `{"error":{"message","type","code"}}` shape defensively and falls back to the HTTP status. |

## R1 Context exhaustion

- Decision: new `FailureKind::ContextExhausted`; sources: Claude `model_context_window_exceeded` stop
  reason (normalised in `send()`), Claude 400 whose message mentions "too long", "context window" or
  "context length"; OpenAI-compatible error `code` `context_length_exceeded` or message keywords
  "context length", "context window", "maximum context", "too many tokens".
- Rationale: typed failure with a precise remediation; the exact Claude "prompt is too long" wording
  is not quoted on the verified pages, so a keyword heuristic is documented as such.
- Alternatives: keep as invalid request (rejected: user cannot act on it).

## R2 Backoff

- Decision: `delay(n) = retry-after if given else min(cap, base * 2^n) * (1 - jitter * u_n)`,
  `u_n = (splitmix64(seed + n) >> 11) / 2^53` (a double in [0, 1)), result floored to whole milliseconds; defaults base 500 ms, cap 8 s, jitter 0.2, 2 retries.
- Rationale: matches the documented SDK range; deterministic for tests and audit replay.

## R3 Spend limits

- Decision: 400 with message prefix "You have reached your specified" -> `spend_limit`; existing
  402/`billing_error` and `enforced_spend_limit_reached` mappings kept. Never retried.

## R4 Fallback

- Decision: `sendWithVisibleFallback` refuses remote fallbacks before sending (existing MG-167 rule),
  never falls back after `cancelled`, attaches a `FallbackNotice` ("primary failed (<kind>); answered
  by <provider>"); `sendWithLocalFallback` stays for compatibility.
