# Research: MG-587 One-step Claude connect

Sources (register IDs, docs/research/sources.json): S1030 (List Models API reference), S1031 (Claude API errors).
Both read once, read-only, on 2026-12-01. No real API request was made; no key was used.

## R1 - Validating a key without spending

- **Decision**: validate with `GET /v1/models` (official List Models endpoint), not a Messages call.
- **Rationale**: listing models is authenticated (a rejected key returns 401 `authentication_error`, S1031) and
  generates no tokens; the same response is the model catalogue the selection needs (S1030).
- **Alternatives**: a one-token Messages request (billable, needs a model id up front - rejected); the token-count
  endpoint (needs a model id - rejected).

## R2 - Pagination

- **Decision**: `limit=1000` (documented maximum, default 20), follow `has_more` with `after_id=<last_id>`, at most
  10 pages; `has_more` without `last_id` is malformed.
- **Rationale**: S1030 documents `limit` 1..1000, `has_more`, `first_id`, `last_id` and `after_id`.
- **Alternatives**: default page size (more requests); unbounded paging (rejected: a misbehaving server could loop).

## R3 - Which model is "the newest Opus"

- **Decision**: `line == "opus"` when the `line` key is present; null line = not Opus; active before deprecated;
  retired excluded; newest `created_at`; ties and epoch/unknown dates by the API's list order (newest first).
- **Rationale**: S1030 says more recently released models are listed first; `created_at` is the release time and may
  be an epoch value when unknown; `line` names the model line and the reference says not to infer a line from the id;
  `lifecycle` is active, deprecated or retired, and retired models are listed only on request.
- **Alternatives**: parse the id (explicitly discouraged by S1030); hard-coded id (owner: never).
- **Fallback**: responses without a `line` key (older API versions) use the display name containing "Opus".

## R4 - Error classification

- **Decision**: 401 -> invalid key; 403 -> no access; 429/529 -> rate limited (try later); 402 billing and other
  4xx/5xx -> provider error; transport failures -> network.
- **Rationale**: S1031 status table (400 invalid_request_error, 401 authentication_error, 402 billing_error,
  403 permission_error, 404 not_found_error, 429 rate_limit_error, 500 api_error, 504 timeout_error,
  529 overloaded_error). The existing `parseMessagesError` already decodes this body shape and is reused.

## R5 - Headers and transport

- **Decision**: reuse the Messages adapter's pinned `anthropic-version` and `authorization: Bearer` header (S1030's
  example uses the same), the single guarded transport (policy first, TLS 1.2+ with verification, no redirects, size and
  time bounds), request-scoped approved-remote settings that admit only `api.anthropic.com:443`.
- **Alternatives**: a separate network path (rejected: would bypass the MG-139/170 policy).

## R6 - Testability without real calls

- **Decision**: the HTTP models port takes an optional transport function; tests pass a scripted mock (labelled mock,
  records every request) for each path, plus one loopback mock server run through the real guarded transport.
- **Rationale**: owner rule: no real API call until MG-606; mocks never count as real models.

## Limitations

- The model fields are as documented on 2026-12-01; the real response is checked only by MG-606 (owner cap).
- The display-name fallback for a missing `line` is a heuristic for older API versions only.
