# Feature Specification: MG-559 Crash after dispatch

**Feature Branch**: `worktree-agent-a1f399a845d2cfd9a` (spec directory `559-mg-559-crash-after-dispatch`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-559 Crash after dispatch: Kill process during provider call or before receipt commit. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Uncertain request visible; no automatic resend or budget refund assumption. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 item 2 (validate and commit the result atomically before showing it; if the
response is incomplete or the commit failed, do not claim saved; expose the uncertain result and a retry choice) and
section 6 (unknown usage labelled unknown, conservative reservation for uncertain outcomes, explicit retry
authorization, no hidden duplicate charges). Reuses the MG-558 fault-injection harness (tests/fault/) and the request
journal (MG-339/340/341), provider budget ledger (MG-485), provider factory (MG-482), startup recovery (MG-346) and
resume routing (MG-494).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals.

- Q: Where exactly is "during the provider call"? → A: Inside the scripted transport after it recorded the attempt (the
  request has left) and before it returns an answer.
- Q: Where exactly is "before receipt commit"? → A: Two points: after the chain returned a valid answer (the budget
  ledger has settled the attempt) but before the receipt starts, and inside the receipt's write transaction before its
  COMMIT statement runs.
- Q: What does "no budget refund assumption" mean in a test? → A: The single accounted total after reopening equals the
  total acknowledged before the kill, the ledger record keeps its state (an open attempt stays charged at its
  reservation, a settled one keeps its reported cost), and abandoning the uncertain request does not lower the total.
- Q: Does the person see the request? → A: Yes: the pending decision (outcome unknown, choices retry/abandon, "may
  already have been charged") and the resume overview item (state unknown, billable).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A request whose answer was lost is shown as uncertain, not resent (Priority: P1)

The program sent the request and died before the answer was safely stored. On reopening, the musician sees that the
request was sent, that its outcome is unknown and that it may already have been charged, with Retry and Abandon. Nothing
is resent automatically and no result appears that was not stored.

**Independent Test**: Kill at each of the three points; reopen through the studio; count transport attempts; check the
classification, the budget and the absence of unstored results.

**Acceptance Scenarios**:

1. **Given** a kill during the call, after the answer arrived, or inside the receipt transaction, **When** the song is
   reopened, **Then** the transport attempt count is still 1, the request is uncertain with choices retry and abandon,
   and no candidate or proposal exists.

### User Story 2 - Nothing is refunded by assumption (Priority: P1)

**Acceptance Scenarios**:

1. **Given** any of the three kills, **When** the song is reopened, **Then** the accounted budget equals the
   acknowledged one and the ledger record keeps its state.
2. **Given** the uncertain request, **When** the musician abandons it, **Then** the accounted budget does not decrease.

### User Story 3 - Retrying is the person's explicit, acknowledged choice (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the uncertain request, **When** the musician retries without acknowledging the possible duplicate charge,
   **Then** it is refused and nothing is sent; **When** acknowledged, **Then** exactly one new request is sent and
   charged on top of the earlier one.

### User Story 4 - The checks would notice a broken recovery (Priority: P2)

Sensitivity: an automatic resend, a refund (the open ledger attempt settled as unsent) and a lost request record are
reported by the oracle.

### Edge Cases

- A kill after the receipt committed belongs to MG-560 (the result is stored and must appear).
- Repeated reopen sends nothing (MG-558 harness slot covers the dispatch-mark state; here every point reopens once raw
  and once through the studio).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The test MUST kill a real helper process at `in-call`, `response-before-receipt` and
  `receipt-in-transaction` after it reported the acknowledged state.
- **FR-002**: After each kill the reopened canonical state MUST equal the acknowledged one before recovery, and contain
  no candidate or proposal.
- **FR-003**: Reopening through the studio's startup MUST make zero transport attempts (transport attempt log stays at 1;
  process transport counters unchanged).
- **FR-004**: After reopening the request MUST be uncertain with choices retry and abandon, the explanation MUST say it
  may already have been charged, and the resume overview MUST list it as unknown and billable.
- **FR-005**: The accounted budget MUST equal the acknowledged one after reopening and after abandoning; the ledger
  record MUST keep its state.
- **FR-006**: A billable retry without acknowledgement MUST be refused with zero attempts; an acknowledged retry MUST
  send exactly one request.
- **FR-007**: Sensitivity checks MUST show that an automatic resend, a refund and a lost request record are reported.
- **FR-008**: Offline only, scripted labelled mocks; process-kill simulation labelled; no prompt text or personal paths
  in helper output.

### Non-goals

- Changing the journal, ledger or recovery behaviour; real providers; power cut (MG-351 owner step); crashes after the
  receipt committed (MG-560).

### Key Entities

- Kill points, acknowledged state, transport attempt log, crash oracle (as in MG-558).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 kill points: request visible as uncertain, 0 automatic resends.
- **SC-002**: 3 of 3 kill points and the abandon path: accounted budget unchanged (0 refunds).
- **SC-003**: Explicit retry: 0 attempts without acknowledgement, exactly 1 with it.
- **SC-004**: 3 of 3 sensitivity defects reported.

## Assumptions

- Process termination stands for a crash, not a power cut.
- The answer used is a scripted mock answer; the response validation is the chain's own.
