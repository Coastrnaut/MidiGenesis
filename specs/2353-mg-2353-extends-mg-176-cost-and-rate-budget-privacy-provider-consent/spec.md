# Feature Specification: A capped request must state its output limit (MG-2353)

**Feature Branch**: `feat/r7-g003-privacy`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-2353 (R8-080), extends the passed MG-176 cost and rate budget. Part 1: AC-1 ("refuse a cost-capped
provider call without max_tokens").

## Clarifications

### Session 2026-12-22

Autonomous run: documented reversible defaults under the owner's standing rule, not owner approvals.

- Q: Which failure kind does the refusal carry? → A: Invalid request (the caller must state a limit; never retried), with code `budget.max_tokens_missing`.
- Q: Does the refusal count as a cap hit of its call class? → A: No; it is not a crossing of a cap, only a request the caps cannot bound.
- Q: Which check comes first when a billable request also has no price? → A: The existing missing-price refusal (`budget.price_missing`) keeps its place first, so earlier outcomes do not change; the new check runs next, before the cap crossings.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A capped session never admits a request with an unbounded answer (Priority: P1)

A person set a cost cap (or an output-token or total-token cap) for a session with a paid model. Before each request
the studio adds the request's worst case to what was used: an upper estimate of the input plus the most output the
request allows. A request that states no output limit has a worst case of zero output today, so it is admitted even
though its answer could cost far more than the cap allows. Now such a request is refused before anything is sent,
with a message saying its worst case cannot be bounded.

**Why this priority**: AC-1; a cap that a missing limit can bypass is not a cap (no unauthorized spending).

**Independent Test**: With a scripted provider that counts sends (no network), send a request without an output limit
under each cap, and one with a positive limit, and count the sends.

**Acceptance Scenarios**:

1. **Given** a cost cap, **When** a request with no positive output limit is sent, **Then** it is refused with
   `budget.max_tokens_missing`, the message says the worst case cannot be bounded and nothing was sent, and the
   provider receives 0 requests.
2. **Given** an output-token cap or a total-token cap, **When** the same request is sent, **Then** it is refused the
   same way.
3. **Given** a cost cap, **When** a request with a positive output limit within the cap is sent, **Then** it is
   admitted as before (1 send).
4. **Given** no cost, output-token or total-token cap, **When** a request with no output limit is sent, **Then** it is
   admitted as before.
5. **Given** the planted MG-176 behaviour (no refusal), **When** the check runs, **Then** it fails.

### Edge Cases

- A negative output limit counts as no limit.
- The refusal is recorded as an attempt that was not sent and costs nothing, like other checks before sending.
- The over-cap approver is not asked: approving a cap crossing cannot make an unbounded worst case bounded.
- A request-count, input-token, duration or pace limit alone does not trigger the refusal (they do not depend on the
  output limit).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a cost, output-token or total-token cap is set, a request whose output limit is not positive MUST be
  refused before sending with `budget.max_tokens_missing`.
- **FR-002**: The refusal message MUST say the worst case cannot be bounded and that nothing was sent.
- **FR-003**: The over-cap approver MUST NOT be asked for this refusal, and it MUST NOT count as a cap hit.
- **FR-004**: The refusal MUST be recorded as a not-sent attempt with no charge.
- **FR-005**: Requests with a positive output limit, and sessions without those caps, MUST behave as before.
- **FR-006**: Every test MUST use scripted providers only: zero outbound connections, no spend.

## Success Criteria *(mandatory)*

- **SC-001**: 3 cap kinds x a request without an output limit: 0 sends each, refusal code `budget.max_tokens_missing`.
- **SC-002**: A request with a positive limit under a cost cap: 1 send; no cap and no limit: 1 send.
- **SC-003**: The approver is called 0 times for the refusal.
- **SC-004**: The planted MG-176 behaviour fails the check (1 of 1).

## Assumptions

- AC-2: the missing-price refusal itself is already checked by MG-176/RP-179 tests (tests/unit/test_budget.cpp
  `unknownPriceIsLabeledNeverZero` and the `budget.price_missing` refusal); its restart and reporting scope is a
  proposed split part.
- Shipped adapters always set a positive output limit; the refusal guards custom and future callers.
