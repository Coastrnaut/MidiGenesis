# Feature Specification: MG-168 Claude Messages API

**Feature Branch**: `main` (spec directory `168-mg-168-claude-messages-api`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-168 Claude Messages API: Implement Qt Network adapter for official Anthropic Messages API, version headers and selected model. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Mock contract tests against documented request/response shapes; real call separate. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals. Genuine owner blockers recorded: (1) which provider(s) to enable,
the API key and any spending are owner decisions; nothing is enabled by default; (2) the real Claude
call is MG-181 and remains pending/blocked on the owner.

- Q: Which authentication header is sent? → A: `Authorization: Bearer <key>` only. The official API overview (fetched 2026-11-30) lists it as the primary header and `x-api-key` as a still-supported legacy fallback; sending exactly one header avoids ambiguity. Reversible: a one-line constant.
- Q: Which API version is pinned? → A: `2026-10-21` (current per the official versioning page, fetched 2026-11-30); it rejects `temperature`, `top_p` and `top_k`, so none are sent. Re-verify at MG-181/MG-298.
- Q: How are the mock contract tests demonstrated without a real call? → A: A 127.0.0.1 mock server (local-only network mode) records each request and replies with hand-written bodies shaped per the official reference; tests use the fake key `test-key-not-real-0000`; the HTTPS rule for the official host is proven by policy-level tests (approved-remote mode with the allowlisted host is accepted, plain HTTP and non-allowlisted hosts are refused without connecting).
- Q: How are content blocks other than text and tool use handled? → A: Ignored (for example thinking blocks, whose text is empty by default on current models); they never become user-visible text.
- Q: Is a refusal stop reason a successful response? → A: No: it is a non-retryable `refusal` failure whose message names the refusal category from `stop_details` when present; any partial text is not returned to callers.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Ask Claude through the official API (Priority: P1)

A user who has explicitly enabled the approved-remote network mode, added the official Anthropic API
host, selected a Claude model and supplied an API key asks MidiGenesis for help (a plan, a critique,
a tool call). MidiGenesis sends one request shaped exactly as the official Messages API documents and
turns the answer into the shared provider response (text, tool calls, stop reason, usage, model,
request id).

**Why this priority**: This is the round-2 Claude backend; every Claude-assisted feature depends on it.

**Independent Test**: Point the adapter at a local mock server that records the request and returns
documented response shapes; check every outgoing header and body field and every parsed response field.

**Acceptance Scenarios**:

1. **Given** a configured model and credential and a local mock server, **When** a request with a system text, one user turn and a tool definition is sent, **Then** the mock receives a POST to `/v1/messages` carrying the pinned API version header, exactly one authentication header, a JSON content type, and a body with `model`, `max_tokens`, `messages`, `system` and `tools` and no sampling parameters the pinned version rejects.
2. **Given** the mock returns a documented message with text and `tool_use` blocks, **When** it is parsed, **Then** the response carries the concatenated text, each tool call (id, name, input object), stop reason "tool use", input/output/cache token usage and the request id from the response header.
3. **Given** the selected model id, **When** the request is sent, **Then** that exact id is used; there is no built-in default model.

---

### User Story 2 - Clear, typed errors from the API (Priority: P1)

When the API answers with an error (invalid request, authentication, permission, not found, request
too large, rate limit, spend limit, server error, overload, timeout), the user sees a specific reason
and later retry/budget features know whether a retry is permitted.

**Why this priority**: Without typed errors the user cannot distinguish a bad key from an overload,
and retries could spend money on non-retryable errors.

**Independent Test**: A table of documented error bodies and statuses returned by the mock maps to the
expected failure kind, retryable flag, retry-after delay and request id.

**Acceptance Scenarios**:

1. **Given** a 429 with `retry-after: 7`, **When** parsed, **Then** the failure is "rate limited", retryable, with a 7 s delay.
2. **Given** a 429 whose error details carry the spend-limit code, **When** parsed, **Then** the failure is "spend limit" and not retryable.
3. **Given** a 529 `overloaded_error`, **When** parsed, **Then** the failure is "overloaded" and retryable; given an `x-should-retry: false` header on a 500, **Then** it is not retryable.

---

### User Story 3 - Nothing leaves the machine without the user's configuration (Priority: P1)

If networking is offline, the host is not allowlisted, no model is selected or no credential is
available, the adapter refuses before opening any connection.

**Why this priority**: Offline-first and explicit opt-in are constitutional.

**Independent Test**: With a listening local server, each refusal case leaves the server with zero
connections.

**Acceptance Scenarios**:

1. **Given** default (offline) settings, **When** a request is sent, **Then** it fails "offline" and no connection is opened.
2. **Given** no credential, **When** a request is sent, **Then** it fails "credential missing" and no connection is opened.
3. **Given** approved-remote mode without the Anthropic host allowlisted, **When** a request is sent to the official endpoint, **Then** it fails "policy refused" (not allowlisted) without any connection.

---

### User Story 4 - Stop reasons handled honestly (Priority: P2)

Every documented stop reason is recognised; a refusal is surfaced as a refusal (not as content), a
truncated answer is marked as truncated, and an unknown future stop reason is tolerated.

**Why this priority**: Prevents applying truncated or refused output as if complete.

**Independent Test**: Golden responses, one per documented stop reason plus an unknown value.

**Acceptance Scenarios**:

1. **Given** a response with stop reason `refusal`, **When** parsed, **Then** the outcome is a "refusal" failure (not retryable) that names the refusal category when present.
2. **Given** `max_tokens`, **When** parsed, **Then** the outcome is successful with stop reason "max tokens" so callers can refuse to auto-apply it.

### Edge Cases

- Response body that is not JSON, not a `message`, or has no `content` array: malformed response.
- `tool_use` block without id/name or with a non-object input: malformed response.
- Unknown content block types (for example thinking or future types): ignored, never shown as text.
- Error body that is not JSON: failure kind from the HTTP status alone.
- Redirect responses: refused, never followed.
- Cancellation during the request: "cancelled" without a partial result.
- Timeout: "timeout", retryable.
- The API key must never appear in failure messages, request ids or logs produced by the adapter.
- A base URL that is not HTTPS for a non-loopback host: refused by the networking policy.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The adapter MUST implement the MG-167 provider contract with Claude capabilities (remote, tools, structured output, system prompt, credential and consent required).
- **FR-002**: Requests MUST be HTTPS POSTs to `<base>/v1/messages` with a pinned API version header (single constant), exactly one authentication header, and a JSON content type. The base defaults to the official API origin and may be replaced only by a configuration the networking policy accepts.
- **FR-003**: The request body MUST contain `model` (the user-selected id, never a built-in default), `max_tokens`, `messages` (user/assistant turns), and optionally `system`, `tools` (name, description, input schema, strict flag) and structured-output format; it MUST NOT contain sampling parameters the pinned version rejects, nor `stream: true`.
- **FR-004**: Successful responses MUST be parsed into text (text blocks concatenated in order), tool calls (from `tool_use` blocks), stop reason (raw value kept), usage (input, output, cache creation, cache read), model and request id (response header, falling back to the body `request_id` when present).
- **FR-005**: Error responses MUST be parsed into typed failures from the HTTP status and documented error type, honouring `retry-after` and `x-should-retry`, detecting the documented spend-limit error code, and keeping the request id.
- **FR-006**: The networking policy (MG-139) MUST be evaluated before any network object exists; missing model or missing credential MUST be refused before any connection.
- **FR-007**: A `refusal` stop reason MUST yield a non-retryable "refusal" failure; `max_tokens`, `model_context_window_exceeded` and `pause_turn` MUST be reported with their stop reasons and never silently treated as complete answers by the adapter's callers.
- **FR-008**: The API key MUST NOT appear in any failure message, response field or diagnostic produced by the adapter.
- **FR-009**: Credentials MUST be obtained through a credential source supplied by the caller (secure storage is MG-169); the adapter itself MUST NOT read files, settings or environment variables for keys.
- **FR-010**: The adapter MUST NOT open a second transport: it MUST reuse the single guarded transport already registered in the threat model.
- **FR-011**: Timeouts, cancellation and redirects MUST behave as in the existing guarded transport (bounded, abortable, never followed).

### Key Entities

- **Claude configuration**: base URL, selected model id, API version (pinned constant), timeout, maximum output tokens, network settings, credential source.
- **Credential source**: caller-provided function returning the key or nothing.
- **Messages request/response**: as documented by the official API reference (see research).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the outgoing header and body contract checks pass against the mock (version, auth, content type, path, model, max tokens, messages, system, tools, structured output, no rejected sampling fields).
- **SC-002**: All 7 documented stop reasons plus one unknown value are parsed correctly in golden tests.
- **SC-003**: At least 12 documented error situations map to the expected failure kind, retryable flag and retry delay with zero mismatches.
- **SC-004**: Zero connections are made in the offline, not-allowlisted, missing-credential and missing-model tests.
- **SC-005**: The API key string never appears in any failure text across all tests.
- **SC-006**: No real network call is made and no real key is used in any test; real-provider validation remains a separate owner-run step (MG-181).

## Assumptions

- Scope limit (lead review 2026-11-30, autonomous decision, not owner approval): the official overview page lists `anthropic-workspace-id` as required with an API key that is not scoped to a workspace. MG-168 sends no workspace header, so it supports workspace-scoped keys only; an optional, validated workspace id (non-secret, settings-backed) is deferred to MG-172 together with key entry. A request made with an unscoped key fails with the server's typed error and is not retried silently.
- Non-goals: streaming (MG-175), retries and budgets (MG-176/177), secure credential storage (MG-169), endpoint hardening (MG-170), consent dialog (MG-171), provider settings UI (MG-172), real calls (MG-181).
- Facts about the official API are taken from the official documentation as verified on 2026-11-30 and recorded in research.md; they are living documents and must be re-verified at MG-181/MG-298.
- Tests use a plain-HTTP loopback mock server in local-only mode; the HTTPS requirement for the official host is enforced by the networking policy and tested at the policy level.
