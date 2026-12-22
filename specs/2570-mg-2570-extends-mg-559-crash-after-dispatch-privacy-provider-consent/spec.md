# Feature Specification: No automatic resend after a failed provider call in the plan path (MG-2570)

**Feature Branch**: `feat/r7-g003-privacy`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-2570 (R8-297), extends the passed MG-559 crash after dispatch. AC-1: resend paths other than a crash (the
plan request's re-request after a provider error, rate-limit and 401/403 resends) are specified and tested; an
uncertain provider call is never resent automatically.

## Clarifications

### Session 2026-12-22

Autonomous run: documented reversible defaults under the owner's standing rule, not owner approvals.

- Q: Which error code does the plan request return after a failed provider call? → A: The existing `plan.retries_exhausted` (already classed as "AI service did not answer"), with a message that names the provider failure and says it was not resent; no new code, so the studio's failure class and advice do not change.
- Q: What does the fallback announcement say? → A: The existing note "provider failed (<message>); algorithmic fallback", whose message now contains "not resent" and the failure kind (for example `[timeout]`).
- Q: Does a provider error after an earlier invalid reply end the attempts too? → A: Yes; any failed provider call ends them, whatever came before.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A failed provider call is not sent again by itself (Priority: P1)

A person asks the studio to compose with Claude. The request times out, the connection drops, the provider answers
with a server error, refuses the key (401) or the permission (403), or rate-limits it after the budget loop's own
bounded retries. Today the plan request sends the same request again by itself, up to its attempt limit, even though
the first one may already have been processed and charged. Now the first failed call ends the provider attempts: the
provider is called once, the studio announces that it continues offline and names the failure, and nothing is resent.

**Why this priority**: AC-1; an uncertain request may already have been processed and billed, so a hidden resend can
charge twice, and a 401/403 resend cannot succeed.

**Independent Test**: With scripted counting providers (no network), run the plan request for each failure and count
the provider calls.

**Acceptance Scenarios**:

1. **Given** a provider that times out, **When** a plan is requested with up to 3 attempts, **Then** the provider is
   called exactly once, the plan falls back offline, and the announcement names the failure and that it was not resent.
2. **Given** a dropped connection, a server error, a 401, a 403 or a rate limit, **When** the same plan is requested,
   **Then** each case calls the provider exactly once and falls back with the announcement.
3. **Given** the planted pre-change loop (re-request after a provider error), **When** the check runs, **Then** it
   fails.

---

### User Story 2 - A reply that is not a valid plan is still repaired (Priority: P2)

The model answered, but the reply was not a valid plan. The studio asks once more with the reason (MG-061 bounded
repair), as before: the model's answer arrived, so nothing is uncertain.

**Why this priority**: keeps the existing bounded repair unchanged while removing the resend.

**Independent Test**: A scripted provider returns an invalid reply, then a valid plan: 2 calls, plan from the provider.

**Acceptance Scenarios**:

1. **Given** an invalid reply followed by a valid plan, **When** a plan is requested with 3 attempts, **Then** the
   provider is called twice and the plan comes from the provider.
2. **Given** an invalid reply followed by a provider error, **When** a plan is requested with 3 attempts, **Then** the
   provider is called twice (no third call) and the plan falls back with the announcement.

### Edge Cases

- A provider error on the first call with an attempt limit of 1 behaves as before (1 call, fallback).
- Rate-limit retries inside the budget loop (budget-checked and recorded, MG-176/MG-177) are unchanged; this feature only
  stops a second layer of resends on top of it.
- A mock provider's failure is handled the same way and is never reported as a real model.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After a failed provider call the plan request MUST NOT call the provider again.
- **FR-002**: The failure report MUST name the provider failure and state that it was not resent (code `plan.retries_exhausted`, message containing "not resent").
- **FR-003**: The plan path MUST fall back offline with its existing announcement (never silent).
- **FR-004**: A reply that arrived but is not a valid plan MUST keep the bounded repair re-request.
- **FR-005**: Rate-limit retries MUST stay only in the budget loop, unchanged.
- **FR-006**: Every test MUST use scripted providers only: zero outbound connections, no spend.

## Success Criteria *(mandatory)*

- **SC-001**: 6 failure kinds (timeout, dropped connection, server error, 401, 403, rate limit) each give exactly 1
  provider call with a 3-attempt limit.
- **SC-002**: Each of the 6 falls back offline with an announcement naming the failure and "not resent".
- **SC-003**: An invalid reply then a valid plan gives 2 calls and a provider plan.
- **SC-004**: The planted pre-change loop fails the check (1 of 1).

## Assumptions

- MG-559's crash-after-dispatch path (uncertain on reopen, never resent) is unchanged and keeps its own tests.
- No studio screen changes: the announcement text comes from the existing fallback report.
