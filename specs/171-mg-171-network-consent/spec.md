# Feature Specification: MG-171 Network consent

**Feature Branch**: `main` (spec directory `171-mg-171-network-consent`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-171 Network consent: Show destination, data categories, model, cost controls and per-session or persistent opt-in. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: No outbound request before affirmative opt-in; revoke cancels queued work. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals. No consent is pre-granted by this feature; granting consent for a
real provider is an owner/user action (and the real call is MG-181, owner-blocked).

- Q: Where is consent enforced: in the UI or in the service layer? → A: In the service layer, as a gate wrapping any provider whose capabilities say it requires consent; the dialog only records the user's choice. A caller that skips the dialog still cannot send.
- Q: What identifies a consent? → A: The triple destination (scheme://host:port) + provider name + model; any change requires a new consent.
- Q: Where are persistent grants stored and what do they contain? → A: Per-user settings under `consent/<hash>`, holding only the destination/provider/model identity string; never keys, prompts or project data.
- Q: How is "revoke cancels queued work" demonstrated? → A: A queue of three requests to a 127.0.0.1 server that never answers; revocation is triggered from the event loop while the first request is in flight; expected: first `cancelled`, the others `consent_required` with code `consent.revoked`, one connection in total, completion far below the 20 s request limit.
- Q: Is the per-session request limit reset by re-granting? → A: The counter belongs to the gated provider instance (one session of use); a new instance after revocation or restart starts from zero.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Nothing is sent until I say yes (Priority: P1)

Before MidiGenesis sends anything to a remote model provider (Claude, or an approved compatible
HTTPS host), the user sees where the data would go, which provider and model, which categories of
data would leave the machine, the limits that apply and a note on cost, and must actively choose
"Allow". Until then no request is made; closing the prompt or choosing "Do not allow" sends nothing.

**Why this priority**: Explicit consent before any remote call is a hard project rule and the
planned mitigation for threat T09.

**Independent Test**: With a listening local test server standing in for the provider and no consent
recorded, a request is refused as "consent required" and the server sees zero connections; after
an affirmative grant the same request is sent.

**Acceptance Scenarios**:

1. **Given** no consent recorded, **When** a remote-provider request is attempted, **Then** it is refused as "consent required" and no connection is made.
2. **Given** the consent prompt, **When** the user presses Enter or closes it, **Then** consent is not granted (the default answer is "Do not allow").
3. **Given** the prompt, **When** the user chooses "Allow", **Then** the request may proceed.

---

### User Story 2 - This session or always (Priority: P1)

The user can allow use for this session only, or always for this exact destination, provider and
model. A session grant disappears when the application restarts; a persistent grant survives and
can be revoked. Consent for one destination or model never covers another.

**Why this priority**: Offers the per-session or persistent opt-in requested by the feature.

**Independent Test**: Session grant not visible from a new session; persistent grant visible from a
new session; a different model or destination has no grant.

**Acceptance Scenarios**:

1. **Given** a session grant, **When** the application restarts, **Then** consent is required again.
2. **Given** a persistent grant for model A, **When** model B is used, **Then** consent is required for B.

---

### User Story 3 - Revoking stops everything (Priority: P1)

When the user revokes consent, the request in flight is cancelled and every queued request for that
destination is dropped without being sent; nothing further is sent until consent is granted again.

**Why this priority**: Required acceptance "revoke cancels queued work".

**Independent Test**: Queue three requests to a slow local test server; revoke while the first is in
flight; the first ends "cancelled", the other two end "consent revoked", the server saw exactly one
connection, and the revocation completes well before the request time limit.

**Acceptance Scenarios**:

1. **Given** three queued requests and one in flight, **When** consent is revoked, **Then** the in-flight one is cancelled and the queued ones never start.

---

### User Story 4 - Consented limits are enforced (Priority: P2)

The consent states the maximum output size per request and the maximum number of requests per
session; requests beyond those limits are refused without being sent.

**Why this priority**: Cost control is part of the consent the user gave.

**Independent Test**: With a limit of 2 requests per session, the third request is refused and the
server saw two connections; a request asking for more output than consented is refused.

**Acceptance Scenarios**:

1. **Given** a consent limited to 2 requests per session, **When** a third is attempted, **Then** it is refused as "limit exceeded".

### Edge Cases

- Local loopback providers and local profiles (no remote access) need no consent prompt.
- A mock provider with remote-shaped capabilities is gated exactly like a real one.
- Consent records contain no keys and no prompt text.
- After a revocation, a provider instance that was cancelled must be recreated before use.
- An existing grant means no second prompt.
- Costs are not estimated in currency (no price constants are shipped); the cost note says the provider bills per token to the user's account.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Any provider that declares it requires consent MUST NOT send a request unless a session or persistent grant exists for its exact destination, provider and model; otherwise the request fails "consent required" before any connection.
- **FR-002**: The consent prompt MUST show destination, provider, model, data categories, output-token limit, per-session request limit and a cost note, and MUST offer "this session only" and "always for this destination and model"; "Do not allow" is the default and closing the prompt grants nothing.
- **FR-003**: Session grants MUST live only in memory; persistent grants MUST be stored in per-user settings, contain no secrets or prompt text, and survive restarts.
- **FR-004**: Revoking MUST remove both grant kinds, cancel the in-flight request, and refuse every queued request ("consent revoked") without sending it.
- **FR-005**: Consented limits (output tokens per request, requests per session) MUST be enforced before sending ("limit exceeded").
- **FR-006**: Providers that do not require consent (local) MUST pass through unchanged.
- **FR-007**: The default data categories MUST list what is sent (request text, symbolic composition summary, tool names and schemas) and state that no audio is sent.
- **FR-008**: All controls of the prompt MUST have accessible names.
- **FR-009**: The threat register mitigation "Explicit per-provider consent before the first remote call" (T09, MG-171) MUST be marked implemented with real test names.

### Key Entities

- **Consent request**: destination, provider, model, data categories, output-token limit, per-session request limit, cost note.
- **Consent grant**: none, session or persistent; keyed by destination + provider + model.
- **Work queue**: ordered pending provider requests bound to one consent.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 connections to the stand-in provider before an affirmative grant in every test.
- **SC-002**: After revocation, 0 queued requests are sent and the in-flight request ends within 2 seconds of revocation (well below its 20-second limit).
- **SC-003**: 100% of the prompt's interactive controls have accessible names and the default button is "Do not allow".
- **SC-004**: All historical gates still pass.

## Assumptions

- Non-goals: wiring the prompt into every studio workflow and the provider settings page (MG-172); budgets in currency (MG-176); audit log (MG-180).
- Retention and training facts shown to users are restated from the research register (S072) by MG-292; this feature's prompt states only what is sent and where.
- Tests use 127.0.0.1 stand-in servers with a fake key.
