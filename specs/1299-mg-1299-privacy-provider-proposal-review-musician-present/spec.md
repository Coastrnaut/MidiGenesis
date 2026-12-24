# Feature Specification: Present a cut-off revision answer with its reason and a Retry that sends only on the click (MG-1299)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1299-mg-1299-privacy-provider-proposal-review-musician-present`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1299 (CAP-0013, unit RR12-0018), actor musician, artifact "proposal review", action present; started
under owner decisions 311 and 323. Acceptance: "Script length stop with 8128 reasoning tokens. Capture first failure,
check reason and Retry, then zero sends until click and one after. Plant delayed automatic retry." Test name from the
ledger source CAP-0013: `backlog.cap_0013.ac01_length_stop_retry_on_click`.

**Shared with**: MG-1297 (a failed request can be revised) and MG-1298 (prompt history); which files they share stands in
plan.md. It builds on MG-1293's length-stop message (reasoning share stated only when the provider reported it).

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Which failed requests offer Retry: only length stops, or every failed provider request? → A: Every failed
  provider request (old records included); each retry still needs the click and consent, so widening it adds no
  automatic send. Length stops are the case this feature tests.
- Q: Does Retry make a new request or a new send of the same request? → A: A new send of the same saved request,
  recorded as a send that names the failed outcome it retries; the request keeps its id and history.
- Q: Is each retry budgeted and audited like a first send? → A: Yes; the host sends it through the same consent,
  budget, audit and guarded transport as any send (a new attempt with its own reservation, MG-372); nothing is reused
  from the cut-off attempt.
- Q: What heading does the musician see for a length stop? → A: The existing failure advice title "Answer cut off"
  with its remediation, followed by the stored reason.
- Q: Is the 3-retry limit per request or per session? → A: Per request; other requests are unaffected.

## Background

A musician asks a provider for a revision of a proposal (MG-505). A reasoning model can spend its whole output limit on
hidden reasoning and stop with no answer (a "length stop"). MG-1293 already turns that into one typed failure whose
message says, when the provider reported it, how many of the output tokens were reasoning tokens. The revision request
then shows only "The request failed (response.truncated)", the failure message is not kept, and there is no way to send
the request again: the musician has to type a new one. Sending again must stay the musician's explicit choice: the
answer was charged, so a quiet automatic resend would spend money twice.

### Session 2026-12-23

- Q: How does the spec name the features it shares an area with? → A: Shared with: MG-1297 (a failed request can be revised) and MG-1298 (prompt history); which files they share stands in plan.md (reader ae11, 2026-12-23).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See why the answer was cut off (Priority: P1)

The request is sent once and the provider stops at its output limit with no answer, having used 8128 of its output
tokens on reasoning. The musician sees the request as failed with a plain reason: the answer was cut off because the
output limit was used up, 8128 of the output tokens were reasoning tokens, and raising the output limit may help. A
Retry action is offered.

**Why this priority**: "capture first failure, check reason and Retry".

**Independent Test**: a scripted mock reply with stop reason "length", no text, 8192 output tokens of which 8128 are
reported as reasoning tokens; after the one send, the request reads back as failed with code `response.truncated`, the
reason names "8128 of the 8192 output tokens were reasoning tokens", and Retry is available.

**Acceptance Scenarios**:

1. **Given** the scripted length stop, **When** its outcome is stored, **Then** the request is failed, the code is
   `response.truncated`, the stored reason contains the reasoning share and the advice to raise the output limit, and
   Retry is offered.
2. **Given** a length stop whose provider did not report a reasoning breakdown, **When** it is stored, **Then** the
   reason says the provider did not report how many were reasoning tokens and asserts no cause (MG-1293 rule).
3. **Given** the stored failure, **When** the song is closed and opened again, **Then** the same reason and Retry are
   shown under the heading "Answer cut off", and nothing is sent on opening.

---

### User Story 2 - Nothing is sent until the musician clicks Retry, and exactly one send after (Priority: P1)

After the failure no send happens on its own: not right away, not after any waiting time, not after reopening. When the
musician clicks Retry (and confirms consent for the provider as for any send), exactly one new send of the same saved
request goes out, recorded as a retry of the failed one.

**Why this priority**: "zero sends until click and one after"; the no-automatic-resend rule.

**Independent Test**: an independent counter of provider calls (a counting scripted mock) and of recorded sends; after
the failure and a simulated wait longer than every retry wait the product allows, both counters are unchanged; after
one Retry they are each one higher.

**Acceptance Scenarios**:

1. **Given** the failed request, **When** the simulated clock passes the longest allowed retry wait (60 seconds) and
   the workspace is reopened, **Then** 0 provider calls and 0 new sends are counted.
2. **Given** the failed request, **When** the musician clicks Retry with consent, **Then** exactly 1 provider call and 1
   new send are counted, the send is recorded as a retry of the failed outcome, and the payload is the saved one.
3. **Given** Retry without consent, **When** it is attempted, **Then** it is refused and nothing is sent.
4. **Given** an agent asks for the retry, **Then** it is refused; only the person retries.

---

### User Story 3 - A delayed automatic retry is caught (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a planted sending path that resends a cut-off answer by itself after a short delay, **When** the check
   counts calls before any click, **Then** it sees one extra call and the plant is detected.

### Edge Cases

- A length stop that did return some answer text is not this failure (MG-1293); it follows the existing reply checks.
- Retry is offered for every failed provider request; refused, stored, saved and uncertain requests do not offer it
  (an uncertain one keeps the MG-505 acknowledgement path).
- Revising a failed request (MG-1297) stays available next to Retry; a revision is a new saved request and sends
  nothing, Retry resends the same one.
- At most 3 retries per request; after that Retry is refused (`orch.revision.retry_limit`) and the musician revises or
  writes a new request.
- A retry whose saved payload no longer matches (the candidate's annotation or choices changed) is refused as for any
  send (`orch.revision.payload`).
- A paused, cancelled or completed session refuses the retry; nothing is sent.
- The stored reason holds no prompt, answer text, key or path: it is the product's own failure message, cut to 500
  bytes and passed through the secret and path redaction.
- Requests stored before this feature (no reason field) read as before: failed with the code only (no reason, no
  stop facts); Retry is offered for them like any failed provider request (old route plus the click).
- Mock and replay providers: their failures and retries are labelled mock and never count as a real model.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a provider revision request ends in a length stop with no answer, the stored outcome MUST keep the
  failure code, the failure's reason text and the stop facts (stop reason, output tokens, reasoning tokens when
  reported).
- **FR-002**: The request view MUST present the failed state, the reason and whether Retry is available, read from
  stored records only.
- **FR-003**: No component MUST resend a failed revision request by itself, at once or after any delay or reopening; a
  length stop MUST never be classed as automatically resendable.
- **FR-004**: The person MUST be able to retry a failed provider request; each retry needs the provider consent
  confirmation, sends the saved payload once, and is recorded before the send as a retry linked to the failed outcome.
- **FR-005**: A retry MUST be refused, sending nothing, for agents, without consent, for offline-route requests, for
  any state other than failed,
  after 3 retries, when the payload no longer matches, for a read-only workspace and in a session that is paused,
  cancelled or completed.
- **FR-006**: Records written before this feature MUST read as before; the new fields are optional.
- **FR-007**: The stored reason MUST hold no prompt, answer text, key or path and MUST be at most 500 bytes.
- **FR-009**: The retry limit MUST be 3 per request; each retry MUST go through the same consent, budget and audit
  path as a first send.
- **FR-008**: The check MUST include the planted delayed automatic retry and MUST fail if it is not detected.

### Key Entities

- **Revision outcome** (MG-505 `revision.result`): gains an optional reason and stop facts.
- **Revision retry**: a new send of the same request linked to the failed outcome it retries; counts toward the limit of 3.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After the scripted length stop, the stored reason states the 8128 reasoning tokens and Retry is offered,
  in 100% of runs.
- **SC-002**: Between the failure and the click: 0 provider calls and 0 sends, counted independently, across a
  simulated 60-second wait and a reopen.
- **SC-003**: After one click: exactly 1 provider call and 1 send.
- **SC-004**: The planted delayed automatic retry is detected in 100% of runs.
- **SC-005**: Requests stored before this feature read back identically (same state, code and counts).

## Traceability

- "Script length stop with 8128 reasoning tokens. Capture first failure, check reason and Retry" → User Story 1,
  FR-001, FR-002, FR-007, SC-001. "zero sends until click and one after" → User Story 2, FR-003..FR-005, FR-009, SC-002,
  SC-003. Plant → User Story 3, FR-008, SC-004. Old route → FR-006, SC-005.

## Assumptions

- "Proposal review" is where the musician reviews the revision requests of a proposal (the MG-505 revision request
  list); "present" is showing the failure there.
- The studio window's Retry button and reason text are a GUI split (studio window slot); this feature delivers the
  stored reason, the view fields and the person-only retry in the core, which the panel calls.
- The output limit itself is not changed by Retry (raising it is a separate setting); Retry resends the saved request.
- No carried rows are merged into this item.
