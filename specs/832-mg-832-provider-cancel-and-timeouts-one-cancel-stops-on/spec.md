# Feature Specification: Provider cancel and timeouts: one cancel stops one request, paid answers are kept

**Feature Branch**: `feat/mg-832-provider-cancel-timeouts`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-832 (R6-256) Provider cancel and timeouts: one cancel stops one request, paid answers are kept. Why: theme T33 (End-user reliability); informs paper reasons C12-R3, C12-R4 (moves no claim reason). Who: the person using the MidiGenesis studio GUI. Behaviour: Cancel stops what the person cancelled, and nothing paid for is thrown away. Failure that must be detectable: a request after a cancel is refused, close waits for the provider timeout, or a late ok answer is dropped."

**Source**: RP-178 audit findings F5-01, F5-02 and F5-03 (`docs/lab/eng-support/bug-audit/area-5-orchestration.md`); Round 6 plan entry MG-832.

## Clarifications

### Session 2026-12-04

- Q: Does this touch the no-resend rule? → A: It keeps it: an uncertain request is recorded and held for the person, never resent automatically.
- Q: Real provider runs? → A: No; scripted providers only, 0 USD.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A cancel stops one request, not the connection (Priority: P1)

The person asks the connected model for something (a plan, a role answer, a context action), changes their mind and
presses Cancel. Later in the same studio session they ask again. The new request is sent and answered like any other;
the earlier cancel does not refuse it, and the cancelled request itself is never sent again.

**Why this priority**: today one cancel makes every later AI request in the studio session fail at once with
"cancelled before request; nothing was sent" until the studio restarts (F5-01). The connected model becomes unusable.

**Independent Test**: `core.r6_cancel_is_per_request` drives a scripted slow provider behind the budget layer:
one request is cancelled while in flight, then a second request is sent; no network, no real provider.

**Acceptance Scenarios**:

1. **Given** a connection to a scripted slow provider and one request in flight, **When** the person cancels it,
   **Then** that request ends as cancelled and the scripted provider observes the cancel.
2. **Given** a request was cancelled in flight, **When** the person sends the next request, **Then** the scripted
   provider receives it (two sends in total) and the answer comes back ok.
3. **Given** a cancel arrives while nothing has been sent yet for the current request, **When** that request starts,
   **Then** it is refused with "nothing was sent" and the next request after it is sent normally (the cancel is
   consumed by exactly one request).
4. **Given** a request was cancelled, **When** the next request is answered, **Then** the cancelled request was not
   resent automatically (the scripted provider's send count equals the number of requests the person made).
5. **Given** the feature's three named tests, **When** they run, **Then** every provider they use is scripted: zero
   real provider calls, zero outbound connections, 0 USD (FR-008).
6. **Given** the Release build of this feature, **When** `core.r6_cancel_is_per_request`,
   `gui.r6_composer_cancel_stops_request` and `core.r6_role_late_answer_kept` run, **Then** all three pass and the core
   modules changed here still build without Qt (FR-009, FR-010; the lead's gate builds the Qt-free core preset).

---

### User Story 2 - Composer Cancel and window close stop the request in flight (Priority: P1)

During a composer session with a slow Claude or local model request, the person presses Cancel or closes the window.
The request in flight is stopped at once; the session returns within 2 seconds; the status tells the person that the
stopped request's outcome is unknown, that it may be charged, and that it is not resent. They can start a new session
immediately.

**Why this priority**: today Cancel only stops the next role, the request keeps running (and is paid) until the
provider answers or times out (up to 300 s), and closing the studio freezes the window meanwhile (F5-02).

**Independent Test**: `gui.r6_composer_cancel_stops_request` (offscreen, with a test timeout) runs the composer session
service with a scripted provider that blocks until cancelled.

**Acceptance Scenarios**:

1. **Given** a composer session whose scripted provider blocks until cancelled, **When** the person presses Cancel
   after the request started, **Then** the session is no longer running within 2 s and the scripted provider saw the
   cancel.
2. **Given** that cancelled session, **When** it has finished, **Then** the status says the request in flight was
   stopped, its outcome is unknown and may be charged, and it is not resent; the provider's send count does not grow
   afterwards on its own.
3. **Given** a cancelled session over the same provider connection, **When** the person starts a new session,
   **Then** the new session is accepted and its first request reaches the scripted provider.
4. **Given** a composer session with a request in flight, **When** the window (the session service) is closed,
   **Then** the close returns within 2 s and the scripted provider saw the cancel.
5. **Given** the composer controls, **When** the person uses the keyboard only, **Then** Cancel is reachable and has
   a screen-reader name, and the uncertain-request status is text (no colour-only cue).

---

### User Story 3 - A slow answer that arrived is kept (Priority: P2)

A local Qwen model or Claude takes 61-300 s to answer a role. The answer arrives complete; its tokens are spent or
paid. The role uses it (or keeps it as a late result) with its token count and cost instead of throwing it away.

**Why this priority**: today a role answer after 60 s is discarded although the provider timeout is 120 s (Claude) or
300 s (local), so slow models waste paid tokens and fall back offline (F5-03).

**Independent Test**: `core.r6_role_late_answer_kept` runs a role request through the budget layer to a scripted
provider whose answer arrives at a simulated 90 s (injected clock).

**Acceptance Scenarios**:

1. **Given** a role deadline left at its default and a scripted provider that answers ok at 90 s, **When** the role
   asks, **Then** the answer is used (provenance source is the provider, no fallback) with its token count.
2. **Given** the same answer, **When** the budget ledger is read, **Then** the attempt is recorded as sent with its
   token usage and a known cost.
3. **Given** a role deadline explicitly set shorter than the answer time (60 s, answer at 90 s), **When** the role
   asks, **Then** the ok answer is still kept and marked as a late result with its arrival time; it is not discarded.
4. **Given** the default role deadline, **When** compared with the provider timeouts (120 s Claude, 300 s local),
   **Then** it is no shorter than either.
5. **Given** a tool-loop turn answered ok after the deadline, **When** the loop continues, **Then** the turn is kept
   (not turned into a timeout).

### Edge Cases

- Cancel with no request in flight: the next request is refused once with "nothing was sent", then requests flow
  again (documented in Assumptions).
- A cancel that arrives after the provider already answered: the answer stands; the cancel is cleared with the request.
- The cancelled request was already sent: it is recorded as sent with an unknown outcome (worst-case cost in the budget
  ledger), never resent.
- An error answer (not ok) after the deadline: handled as before (fallback); only ok answers are kept late.
- A provider that never answers and is not cancelled: the provider's own timeout ends it (unchanged).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A cancel MUST stop only the provider request in flight (or, when none is in flight, the next one
  to start); after that request ends, later requests on the same connection MUST be sent normally.
- **FR-002**: A cancelled request MUST NOT be resent automatically; a cancelled request that was already sent MUST be
  recorded as sent with an unknown outcome (it may be charged) and held for the person to decide (no-resend rule kept).
- **FR-003**: Composer session Cancel MUST cancel the provider request in flight as well as the remaining role runs, and
  the session MUST stop running within 2 s of the cancel when the provider honours cancellation.
- **FR-004**: Closing the composer session (window close, service destruction) MUST cancel the request in flight and
  return within 2 s under the same condition.
- **FR-005**: After a cancelled composer session finishes, its status MUST say in text that the stopped request's
  outcome is unknown, that it may be charged and that it is not resent.
- **FR-006**: The default role deadline MUST be no shorter than the longest provider timeout in use (120 s Claude,
  300 s local preset).
- **FR-007**: An ok provider answer that arrives after the role deadline MUST be kept and labelled a late result with
  its arrival time, token usage and cost; it MUST NOT be discarded. This applies to single requests and tool-loop turns.
- **FR-008**: The feature's tests MUST use scripted providers only: zero real provider calls, zero outbound
  connections, 0 USD. Evidence files MUST contain no credentials, prompt text or provider URLs.
- **FR-009**: The named tests `core.r6_cancel_is_per_request`, `gui.r6_composer_cancel_stops_request` and
  `core.r6_role_late_answer_kept` MUST be registered and pass in the Release build.
- **FR-010**: Offline default, consent, no-silent-switch and no-automatic-resend rules MUST stay unchanged; mg_core
  stays Qt-free.
- **FR-011**: No new UI control is added; Cancel keeps its keyboard path and screen-reader name, and the
  uncertain-request message appears as text in the existing session status (non-colour cue).

### Key Entities

- **Provider request**: one send to a provider; may be in flight, cancelled, answered ok, failed or late.
- **Cancel**: the person's (or the window close's) instruction to stop the request in flight; consumed by one request.
- **Late result**: an ok answer that arrived after the role deadline; kept with arrival time, tokens and cost.
- **Budget ledger attempt**: the record of one send with sent flag, usage and cost (unknown-outcome cancels charged at
  worst case).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After one cancelled request, the next request reaches the provider: scripted send count 2 for 2 requests,
  second answer ok (`core.r6_cancel_is_per_request`).
- **SC-002**: Composer Cancel and close each return within 2 s while the provider would otherwise block for at least
  30 s, and the scripted provider observes the cancel (`gui.r6_composer_cancel_stops_request`).
- **SC-003**: A role answer arriving at 90 s is kept with its token count and a known cost; with a 60 s deadline it is
  kept and marked late (`core.r6_role_late_answer_kept`).
- **SC-004**: Zero real provider calls and zero outbound connections in all three tests.
- **SC-005**: Each named test fails against the pre-feature behaviour (shown in the evidence file).

## Assumptions

- A cancel with nothing in flight is consumed by the next request (refused, nothing sent). This keeps the race between
  pressing Cancel and the worker starting the request safe (nothing sent the person cancelled).
- "Uncertain" means the request was sent and stopped before its answer; the budget ledger already records such
  attempts as sent with the worst-case cost; the composer status names them. No new durable journal is added here
  (F5-06 is a separate finding).
- Existing tests that asserted the old behaviour (a late answer discarded) are updated to the new rule; this is an
  intended behaviour change from the RP-178 audit.
- Evidence: `.autonomy/evidence/MG-832/provider-cancel.md` (commands, exit codes, log sha256, revision).

## Out of Scope

- Cost limits from Provider Studio (F5-04), budget ledger wiring (F5-05), journal on the composer single-request path
  (F5-06): MG-833 and later items.
- Debug builds, paid or live-local provider calls, edits to docs/lab/paper/, ledger/evidence index/owner review writes.
