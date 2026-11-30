# Feature Specification: MG-167 Provider abstraction

**Feature Branch**: `main` (spec directory `167-mg-167-provider-abstraction`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-167 Provider abstraction: Define provider capabilities, structured response, tool call, usage and typed failure contracts; preserve local fallback. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Mock tests for Claude, local compatible and offline providers. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals. No genuine owner blocker exists for this feature; real-provider
validation remains MG-181 (owner-blocked) and is not claimed.

- Q: How are the "Claude" mock tests demonstrated before the real Claude adapter exists (MG-168)? → A: With the scripted mock provider given Claude-shaped capabilities (remote, tools, structured output, credential and consent required); it reports `isMock = true` and its output is never labelled as a real model. MG-168 adds the real adapter tested against a loopback mock server.
- Q: Which failure kinds are marked retryable? → A: Rate limited (not spend limit), overloaded, server error (HTTP 5xx), timeout and unreachable/network; every other kind (offline, policy, consent, credential, authentication, permission, invalid request, not found, malformed, refusal, unsupported, cancelled, spend limit) is not retryable. MG-167 only records the flag; no automatic retry happens.
- Q: When a provider does not report usage, what is recorded? → A: Usage is marked "not reported" with zero counts; consumers must not treat it as "zero tokens used".
- Q: How is a plan produced by a mock provider labelled? → A: Provenance stays exactly `mock` (the existing MG-061 value, preserved so historical tests and fixtures are unchanged); real providers keep `llm:<model>@<provider>`; fallback stays `algorithmic`. The structured response additionally carries `isMock` and the provider name.
- Q: May a fallback chain contain a local compatible provider? → A: Yes, only if it declares no remote access; the chain refuses any remote fallback before calling anything, and the primary provider's own networking policy still applies.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One contract for every model provider (Priority: P1)

A MidiGenesis feature (planner, critic, tool loop) asks "a model" for help without knowing whether
the answer comes from Claude, from a local OpenAI-compatible server (LM Studio/Qwen), or from nobody
because the user is offline. Every provider answers with the same structured response: text, any
tool calls, why generation stopped, how many tokens were used, which provider and model answered, and
whether the answer came from a mock.

**Why this priority**: Every later provider feature (Claude Messages API, tool registry, budgets,
critique) is built on this contract; without it each caller re-implements error and usage handling.

**Independent Test**: Drive the same request through a Claude-shaped mock, the local compatible
provider against a loopback mock server, and the offline provider; every outcome is a well-formed
structured response with identical field semantics.

**Acceptance Scenarios**:

1. **Given** a Claude-shaped mock provider scripted to return text and one tool call, **When** a request is sent, **Then** the response carries the text, the tool call (id, name, structured input), stop reason "tool use", token usage and `isMock = true`.
2. **Given** the local compatible provider configured for a loopback mock server in local-only mode, **When** the server returns a chat completion with usage numbers, **Then** the structured response reports the text, the model reported by the server, input/output token counts and `isMock = false`.
3. **Given** the offline provider, **When** any request is sent, **Then** the response is a failure of kind "offline" with no text and zero usage, and no network object is created.

---

### User Story 2 - Typed failures instead of strings (Priority: P1)

When a provider fails, the caller learns *what kind* of failure happened (networking refused by
policy, offline, consent missing, credential missing, authentication, permission, rate limited, spend
limit, overloaded, server error, timeout, cancelled, unreachable, malformed response, refusal,
unsupported capability, invalid request) together with whether a retry could help, so the UI can
explain it and later budget/retry features can act on it.

**Why this priority**: The current transport reports free-text errors; later features (retry
policy, budgets, consent) need machine-readable failure kinds.

**Independent Test**: A table of mocked server outcomes (HTTP 401, 403, 429, 500, 529, garbage
body, timeout, cancellation, refused URL) maps to the expected failure kind and retryable flag.

**Acceptance Scenarios**:

1. **Given** a loopback mock returning HTTP 429, **When** the local provider is called, **Then** the failure kind is "rate limited" and it is marked retryable.
2. **Given** a loopback mock returning a non-JSON body with HTTP 200, **When** the provider is called, **Then** the failure kind is "malformed response" and it is not retryable.
3. **Given** the default (offline) network settings, **When** the local provider is called, **Then** the failure kind is "offline", carrying the policy refusal code, and no connection is opened.

---

### User Story 3 - Local fallback is preserved and never remote (Priority: P1)

When the selected provider fails or is unavailable, planning still produces a result from the
deterministic offline engine, and the provenance says so. A failed provider never silently hands
the request to another remote provider.

**Why this priority**: Offline-first is constitutional (no silent remote fallback).

**Independent Test**: Plan with a provider that fails (offline, unreachable, malformed); the plan is
produced by the algorithmic planner with provenance "algorithmic" and a note naming the failure kind.
Attempting to configure a remote provider as a fallback is refused.

**Acceptance Scenarios**:

1. **Given** a failing provider, **When** planning with fallback runs, **Then** the algorithmic plan is returned and the report says the provider was not used and why.
2. **Given** a primary provider and a fallback provider whose capabilities say it is remote, **When** a fallback chain is requested, **Then** the chain is refused with a "remote fallback not allowed" failure and the remote fallback is never called.
3. **Given** a successful mock provider, **When** planning runs, **Then** the plan provenance records that a mock produced it (never labelled as a real model).

---

### User Story 4 - Capabilities are declared, not guessed (Priority: P2)

Each provider declares what it can do (remote or local, tool use, structured output, streaming,
system prompt, maximum output tokens, needs a credential, needs consent). A caller that needs a
capability the provider lacks gets an "unsupported" failure before anything is sent.

**Why this priority**: Prevents sending tools or schemas to a provider that cannot honour them.

**Independent Test**: Send a request with tools to a provider declaring no tool use; the response is
an "unsupported" failure and the provider's transport counter stays at zero.

**Acceptance Scenarios**:

1. **Given** the offline provider, **When** its capabilities are read, **Then** it reports no remote access, no tools, no structured output, and needs neither credential nor consent.
2. **Given** a provider without tool support, **When** a request with tool definitions is sent, **Then** an "unsupported" failure is returned and no request is made.

### Edge Cases

- Response with an unknown stop reason value: mapped to "unknown" and the raw value is kept (new values can appear within an API version).
- Usage missing from a response: usage is marked "not reported" instead of claiming zero tokens were used.
- Tool call input that is not a JSON object: the response is a "malformed response" failure.
- Empty tool name or duplicate tool call ids: "malformed response".
- Request with maximum output tokens <= 0 or empty message list: "invalid request" before any transport is used.
- Cancellation before the request starts: "cancelled" without any connection.
- Very large response body (over the existing 4 MiB bound): "malformed response" (too large).
- A mock provider's output must never be reported as a real model result (provenance and `isMock`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST define a single provider contract that accepts a structured request (system text, ordered conversation turns, optional tool definitions, optional output schema, model id, maximum output tokens) and returns a structured response.
- **FR-002**: The structured response MUST carry: success flag, text, zero or more tool calls (id, name, structured input object), a normalised stop reason (end turn, max tokens, stop sequence, tool use, pause turn, refusal, context window exceeded, unknown) with the raw value, token usage (input, output, cache creation, cache read, and whether usage was reported), the answering model id, provider name and kind, mock flag, request id when available, and a typed failure when unsuccessful.
- **FR-003**: Failures MUST be typed with a fixed set of kinds (FR list in User Story 2), a stable machine code, a human-readable message free of secrets, HTTP status when applicable, a retryable flag and an optional retry-after delay.
- **FR-004**: Each provider MUST declare its capabilities: kind (offline, local compatible, Claude, mock), remote access, tool use, structured output, streaming, system prompt, maximum output tokens, credential required, consent required.
- **FR-005**: A request needing a capability the provider does not declare MUST fail with "unsupported" before any transport is used; malformed requests MUST fail with "invalid request" before any transport is used.
- **FR-006**: An offline provider MUST exist that always fails with kind "offline" and never touches the network.
- **FR-007**: A scripted mock provider MUST exist for protocol tests; it MUST report `isMock = true` and MAY be given Claude-shaped or local-shaped capabilities.
- **FR-008**: The existing local OpenAI-compatible transport MUST implement the new contract (text, tool calls, usage, typed failures) while keeping its networking-policy check (MG-139) as the first step and keeping its existing behaviour for current callers.
- **FR-009**: Planning with fallback MUST accept a contract provider and fall back to the deterministic algorithmic planner on any failure, recording the failure kind in the report.
- **FR-010**: A fallback chain MUST refuse any fallback provider that declares remote access; only local or offline providers may serve as fallbacks.
- **FR-011**: The contract types MUST live in the network-free composition core so that core code and core-only builds can use them; transports stay in the optional service layer.
- **FR-012**: Unknown stop-reason values and unknown failure statuses MUST be tolerated (mapped to unknown/server or generic kinds) rather than crashing or being misreported.
- **FR-013**: Retryable MUST be true exactly for rate limited, overloaded, server error, timeout and network-unreachable failures; MG-167 performs no automatic retries.
- **FR-014**: Plans produced through a mock provider MUST carry provenance `mock` (unchanged MG-061 value); real providers `llm:<model>@<provider>`; fallback `algorithmic`.

### Key Entities

- **Provider capabilities**: what a provider can do and requires (kind, remote, tools, structured output, streaming, system prompt, max output tokens, credential, consent).
- **Structured request**: system text, turns (role + text), tool definitions (name, description, input schema, strict flag), optional output schema, model id, max output tokens.
- **Structured response**: outcome of one request (text, tool calls, stop reason, usage, model, provider identity, mock flag, request id, failure).
- **Tool call**: id, tool name, structured input object.
- **Usage**: input, output, cache-creation and cache-read token counts plus "reported" flag.
- **Provider failure**: kind, code, message, HTTP status, retryable, retry-after.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the three provider families (Claude-shaped mock, local compatible against a loopback mock, offline) return structured responses whose fields satisfy the contract in automated tests.
- **SC-002**: At least 10 distinct failure situations are mapped to the expected failure kind and retryable flag in a table-driven test with zero mismatches.
- **SC-003**: In every failure scenario exercised, planning still returns a usable plan from the offline engine (fallback success rate 100%).
- **SC-004**: Zero network connections are observed in the offline-provider, offline-default, unsupported-capability and invalid-request tests.
- **SC-005**: All previously passing native Debug, Release and core-only gates still pass.

## Assumptions

- Non-goals: streaming, retries/backoff, budgets, credentials, consent UI and the Claude network adapter are later features (MG-168..MG-177); this feature only defines the contract and adapts the existing local transport.
- The existing `PlanProvider` interface and its callers remain valid; the new contract is adapted to it rather than replacing it, so historical tests keep passing.
- Token usage for local compatible servers is read from the conventional `usage.prompt_tokens` / `usage.completion_tokens` fields when present.
- Failure messages never include request bodies, prompts or credentials.
- Real-provider validation is MG-181 and is not claimed here.
