# Feature Specification: MG-341 In-flight uncertainty

**Feature Branch**: `worktree-agent-a1c82768e324ac8e8` (spec directory `341-mg-341-in-flight-uncertainty`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-341 In-flight uncertainty: Distinguish never sent, dispatched, response incomplete and committed outcomes. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Restart does not auto-resend unknown billable request; user sees explicit retry choice. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 items 1, 2 and 4 (crash around dispatch is conservatively uncertain; an
incomplete or unvalidated response is not claimed saved but exposed as uncertain with a retry choice; no automatic
network on reopen; late in-flight responses handled explicitly) and section 6 (explicit retry authorization, no hidden
duplicate charges; on reopen show pending tasks and a Resume action, never send automatically); MG-339 receipt and
recovery; MG-340 intent journal (migration 0005 already holds response state and resolution columns).

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker identified.

- Q: How is "in flight" told apart from "unknown"? → A: While the app runs, a dispatched attempt is in_flight; after a
  restart, recovery (MG-339) turns every dispatched attempt without a committed result into uncertain, which is listed
  as unknown. Nothing in this feature changes an attempt that another part of the running app is still waiting on.
- Q: Does a retry reuse the old request digest? → A: By default yes (same request); the caller may pass a new digest
  when it rebuilt the request (for example after context changes). Either way it is a new attempt with its own
  reservation and the retry_of link.
- Q: What does Abandon do to the money already possibly spent? → A: Nothing is refunded or hidden: an abandoned
  attempt that was ever dispatched keeps counting its reservation (or known cost) in the session budget (MG-340 rules);
  a never-sent attempt counts zero once abandoned.
- Q: Where is the explicit choice shown? → A: This feature returns, for each pending item, the outcome, billable flag,
  reserved amount, the offered choices and a plain explanation (for unknown billable: "may already have been charged;
  retrying may charge again"). The recovery browser and composer workspace (MG-342 onward, MG-447 onward) render them as
  keyboard-accessible buttons; tests assert the model, not pixels.
- Q: Is an acknowledgement needed for non-billable retries? → A: No (no charge risk), but the retry is still an explicit
  person-only choice and is recorded.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - After a restart I see exactly what happened to each request (Priority: P1)

When a musician reopens a song after a crash, every AI request that did not finish cleanly is listed with one of four
plain outcomes: never sent, sent but no answer known, answer arrived incomplete, or completed and saved. Nothing is
sent by reopening.

**Why this priority**: The musician must understand what may have been charged and what was saved before deciding.

**Independent Test**: Produce each outcome (including a kill of a child process after sending) and check the listed
outcome of each request after reopening; check the request log did not grow.

**Acceptance Scenarios**:

1. **Given** requests in each state, **When** the workspace is reopened and recovered, **Then** each is classified as
   never sent, dispatched (outcome unknown), response incomplete or committed, and the request log has the same number of
   requests as before reopening.
2. **Given** a stream that ended without its completion marker, **When** the caller records it as incomplete, **Then**
   the request is listed as "response incomplete" (possibly charged), never as saved.

---

### User Story 2 - Re-sending an unknown paid request needs my explicit choice (Priority: P1)

For every request whose outcome is unknown or incomplete, the musician is offered "Retry" and "Abandon". Retrying a
billable request requires acknowledging that it may be charged twice; the retry is a new request linked to the old one,
sent once. For a request that was never sent the musician is offered "Send now" and "Abandon". Only the person can make
these choices.

**Why this priority**: Prevents silent duplicate charges while keeping the musician in control.

**Independent Test**: After a kill following a send, list the pending choices, try to retry without acknowledgement
(refused), retry with acknowledgement (one new request sent), and confirm the old request can never be sent again.

**Acceptance Scenarios**:

1. **Given** an unknown billable request, **When** the pending choices are listed, **Then** it offers Retry (with a
   possible-charge warning) and Abandon, and nothing else.
2. **Given** Retry without the acknowledgement, **When** chosen, **Then** it is refused and nothing is recorded or sent.
3. **Given** Retry with the acknowledgement, **When** chosen, **Then** a new intent linked to the old request is recorded
   (reserving budget again), the old request is marked resolved by the person, and dispatching the new one sends exactly
   once.
4. **Given** Abandon, **When** chosen, **Then** the request is closed, its possible cost stays counted if it was ever
   sent, and it is never offered again.
5. **Given** an agent or system caller, **When** it tries to resolve, **Then** it is refused.

### Edge Cases

- Resolving twice: refused (already resolved).
- Choosing a choice that is not offered for the outcome (e.g. Send now for an unknown request): refused.
- Retry that would exceed the session budget: refused like any intent.
- A late response for an attempt already abandoned or retried: its receipt is refused (attempt no longer dispatched).
- Non-billable (local) unknown request: Retry without acknowledgement is allowed (no charge risk), still explicit.
- Committed requests are never listed as pending.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The journal MUST classify each attempt as exactly one outcome: never_sent (intent), in_flight (dispatched,
  this session), unknown (uncertain), response_incomplete (failed with response state incomplete), committed
  (completed with a candidate), failed (failed with a complete but invalid response) or cancelled.
- **FR-002**: Recording an incomplete response MUST move a dispatched attempt to failed with response state incomplete,
  set its task failed and append an `attempt.incomplete` event, in one transaction; usage stays unknown unless reported.
- **FR-003**: A committed receipt MUST set the journal response state to complete when a journal entry exists; a recorded
  validation failure MUST set it to complete as well (the response arrived but was invalid).
- **FR-004**: Pending decisions MUST list every unresolved attempt whose outcome is never_sent, unknown or
  response_incomplete, with its choices: never_sent -> send, abandon; unknown and response_incomplete -> retry, abandon;
  each item carries a plain explanation stating whether a charge may already have happened.
- **FR-005**: Reopening, recovery and listing MUST NOT send, dispatch or create attempts.
- **FR-006**: Only an actor of kind user MAY resolve (`ws.journal.not_permitted` otherwise); the resolution and the
  actor label are recorded on the journal entry with an `attempt.resolved` event in the same transaction.
- **FR-007**: Retry of a billable unknown/incomplete attempt MUST require an explicit acknowledgement of a possible
  duplicate charge (`ws.journal.confirmation`); it MUST create a new intent with retry_of set in the same transaction as
  the resolution; the old attempt is never dispatched again.
- **FR-008**: Send of a never-sent attempt MUST only record the resolution; the caller then dispatches it once through
  the MG-340 dispatch path.
- **FR-009**: Abandon MUST cancel a never-sent or unknown attempt (failed attempts stay failed) and set the task
  cancelled; budget counting follows MG-340 (a dispatched attempt keeps counting).
- **FR-010**: Resolving an already-resolved attempt or using a choice not offered MUST be refused (`ws.journal.state`,
  `ws.journal.choice`) with nothing stored.
- **FR-011**: Classification, listing and resolution MUST NOT change any song version, lock, plan or revision token;
  they write only attempt, task, journal and event rows, holding actor labels and choice names but no prompt or response
  text.

### Key Entities

- **Outcome**: never_sent, in_flight, unknown, response_incomplete, committed, failed, cancelled.
- **Pending decision**: attempt, task, outcome, billable, choices, explanation, reserved amount.
- **Resolution**: send, retry, abandon; resolved_by (actor label); for retry, the new attempt id.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 requests are added to the request log by reopening, recovery or listing at every tested kill point.
- **SC-002**: 100% of unknown billable requests are listed with exactly Retry and Abandon and a possible-charge
  explanation; 0 retries succeed without the acknowledgement.
- **SC-003**: After an acknowledged retry, the request log grows by exactly 1 when the new request is dispatched, and
  the old request can never be dispatched again.
- **SC-004**: Existing workspace tests pass.

## Assumptions

- The user-facing dialog (buttons, keyboard focus, screen-reader text) is built by the composer/recovery UI features
  (MG-342 onward, MG-447 onward); this feature supplies the choices and plain-language explanations they display.
- "Billable" comes from the intent (MG-340); local endpoints may be non-billable.
- The stand-in sender writes a local request log; no provider is contacted. Process kill only.
- No new migration: migration 0005 already holds response_state, resolution and resolved_by.

## Non-goals

- Querying a provider for the fate of an unknown request (not generally available); automatic retries of any kind.
