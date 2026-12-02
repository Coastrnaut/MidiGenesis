# Feature Specification: MG-590 Connection status and fallback

**Feature Branch**: `590-mg-590-connection-status-and-fallback`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-590 Connection status and fallback: Persistent connection status; on invalid key, rate limit, outage or budget stop, announce and fall back to offline with one-click retry. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Fallback never silent; no automatic resend of uncertain requests; status accessible. Preserve existing functionality and approved Round 3 decisions."

**Dependency and divergence**: Round 4 plan (`docs/round4/round4-plan.md`); depends on MG-589 (local model detection,
same branch) and reuses the MG-493 pause decision, the MG-494 retry ownership and the MG-537 alert center. The Spec
Kit binder has no Round 4 ledger records yet, so the directory was created with `create_new_feature.py --number 590`.
Owner decision 2026-12-01: offer an LLM by default with an announced offline fallback (CLAUDE.md owner amendment).

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker.

- Q: Where does the status come from in the running studio? → A: From the provider factory: every chain reports the start and the outcome of each send to an optional outcome observer (no new chain layer, no change to what is sent). A start for a provider that is not yet connected moves to connecting; a successful outcome to connected <model>; a failed outcome through the failure mapping. Results are marshalled to the window's thread.
- Q: What does Retry run? → A: One connection check of the same provider: for a local server the loopback model list (MG-178 `GET /models`, the MG-589 rule that nothing leaves the computer); for Claude the MG-587 key check through the host's checker seam when present, otherwise the status stays "connecting" until the person's next AI request reports its outcome. Retry never resends the failed request; paused requests stay pending in the MG-493 log.
- Q: Which failures are connection failures and which are request-level? → A: Connection: authentication, permission, missing credential (invalid key); rate limit; spend limit and local budget limit (budget); overload (paused, MG-493) and server error (outage); network and timeout (not reachable); consent required (offline, consent needed); offline/policy refusal and not found (refused). Request-level (no status change): invalid request, refusal, malformed answer, unsupported, context exhausted, cancelled.
- Q: Is the status persisted? → A: No. It is session state; on reopen the studio starts "AI: offline" and contacts nobody until the person asks (Round 3 rule: no automatic contact on reopen).
- Q: Where is the status shown? → A: As a permanent widget in the main window's status bar (next to the save badge), present in every workspace and layout; announcements go through the existing MG-537 alert center (AlertKind::Provider).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The connection state is always visible (Priority: P1)

A musician always sees, in the studio's status area, whether AI is offline, connecting, connected to a named model,
paused (rate or budget limit) or in error, as text that a screen reader can read and that is reachable with the
keyboard.

**Why this priority**: The owner wants AI first with an honest fallback; the person must always know which mode the
studio is in.

**Independent Test**: Drive the state through connect, connected, failure and offline; after each step the status
text names the state (and the model when connected) and is exposed as an accessible description.

**Acceptance Scenarios**:

1. **Given** a fresh studio, **Then** the status reads "AI: offline" and no Retry is offered.
2. **Given** the person connects Claude, **Then** it reads "AI: connecting to Claude" and then
   "AI: connected, Claude, <model>".

---

### User Story 2 - Failures fall back to offline, announced, with one-click Retry (Priority: P1)

When the key is invalid, the provider rate-limits, the provider is unavailable, or a budget limit stops requests, the
studio announces what happened through the alert center, continues offline, and offers one Retry button. Retry checks
the same provider again; it never resends the failed request and never uses another provider.

**Why this priority**: Acceptance "fallback never silent; no automatic resend of uncertain requests".

**Independent Test**: For each failure kind, the transition is announced assertively, the state shows the cause and
"working offline", Retry is visible, and pressing it produces exactly one connection check of the same provider and no
resend.

**Acceptance Scenarios**:

1. **Given** connected, **When** the provider answers 401, **Then** the status reads "AI: error (invalid or missing
   key), working offline", an assertive announcement says MidiGenesis continues offline and nothing was resent, and
   Retry is offered.
2. **Given** connected, **When** a 429 arrives, **Then** the state is paused (rate limit); any suggested wait is shown,
   never acted on automatically.
3. **Given** the song's AI budget is used up, **Then** the state is paused (budget limit) with Retry.
4. **Given** a failure, **When** the person presses Retry, **Then** one check of the same provider runs; on success the
   status returns to connected and the fallback ends; on failure it returns to the failure state with Retry.
5. **Given** a paused request in the workspace (MG-493), **Then** it stays pending for the person's decision; Retry in
   the status bar does not resolve or resend it.

---

### User Story 3 - Request-level problems do not flap the status (Priority: P2)

An invalid request, a refusal, a malformed answer, a context overflow or a cancellation are reported where they
happen but do not change the connection status.

### Edge Cases

- A failure while still connecting (first connection) falls back exactly like a failure after connected.
- Events from provider jobs arrive on worker threads and are applied on the window's thread in arrival order.
- Repeated identical failures are announced once (no alert flood).
- Retry while a check is already running is refused (one check at a time).
- Failures or successes arriving while the person chose offline are ignored.
- A consent requirement shows "offline, consent needed for <provider>" and Retry asks for consent first.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST show a persistent connection status with the states offline, connecting, connected
  <provider, model>, paused (rate limit / budget limit / provider overload) and error (invalid key / provider
  unavailable / not reachable / refused), as text.
- **FR-002**: The status MUST be keyboard reachable and expose its text as the accessible description; Retry MUST be a
  focusable button with an accessible name.
- **FR-003**: Invalid key (401/403/missing), rate limit (429), spend or budget limit (402, MG-485 budget exhausted),
  outage (5xx, overload 529) and unreachable (network, timeout) MUST move the studio to the offline fallback.
- **FR-004**: Every fallback MUST be announced through the MG-537 alert center (assertive) stating that MidiGenesis
  continues offline, that nothing was resent and that Retry checks again; identical repeats are not re-announced.
- **FR-005**: Retry MUST trigger exactly one connection check of the same provider and MUST NOT resend any request,
  switch provider or switch account.
- **FR-006**: Pauses MUST agree with the MG-493 decision (rate limit, spend limit and overload are pauses).
- **FR-007**: Request-level failures MUST NOT change the connection status.
- **FR-008**: The person choosing offline MUST end the fallback without Retry and be announced politely.
- **FR-009**: Status and announcement texts MUST NOT contain provider messages, prompts or keys (codes and fixed text
  only).
- **FR-010**: The studio shell MUST feed the status from real provider exchanges (each request through the provider
  factory reports start and outcome) without changing the provider chain layers.

### Key Entities

- **Connection status**: state, cause, provider kind and label, model, last failure code and HTTP status, suggested
  wait, offline fallback flag, Retry availability, sequence number. In memory only (not persisted).
- **Announcement**: level (polite / assertive) and fixed text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the listed failure kinds produce an announcement and a visible offline fallback (0 silent
  fallbacks in the transition tests).
- **SC-002**: 0 requests are resent by Retry (every Retry yields exactly one connection check of the same provider).
- **SC-003**: Every state has a distinct text and an accessible description; the Retry button is reachable by keyboard.
- **SC-004**: Every transition of the state machine is covered by a test.

## Assumptions

- The connection check after Retry is performed by the host (a model list or status check of the same provider);
  until the MG-587 key check lands, a check for Claude reports through the next real exchange.
- The status is session state, not saved in the workspace (it describes the present connection, not musical work).

## Non-goals

- Automatic retries, automatic provider switching or failover to another remote provider.
- Resolving MG-493 paused requests from the status bar (they stay in the offline fallback panel).
