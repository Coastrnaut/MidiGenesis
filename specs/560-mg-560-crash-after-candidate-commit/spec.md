# Feature Specification: MG-560 Crash after candidate commit

**Feature Branch**: `worktree-agent-a1f399a845d2cfd9a` (spec directory `560-mg-560-crash-after-candidate-commit`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-560 Crash after candidate commit: Kill process immediately after durable candidate write before UI refresh. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Candidate appears on reopen without paid regeneration. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 item 2 (commit candidate, task outcome, usage and event atomically before
showing it available; the musical result is mandatory) and section 6 (on reopen show pending work; do not send
automatically). Reuses the MG-558 fault-injection harness, the request journal receipt (MG-339), MG-363 candidate
storage, the MG-454 approval inbox and the studio startup (MG-346).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals.

- Q: Which candidate writes are covered? → A: Both durable candidate paths: a provider result stored by the request
  journal receipt (candidate + pending proposal), and a role result stored as an MG-363 candidate in a guided session.
- Q: What is "immediately after the durable write"? → A: Right after the COMMIT statement of the write ran (still inside
  the storing call) and right after the storing call returned, before any view refresh.
- Q: How is "appears on reopen" shown? → A: Provider result: the journal lists exactly one available proposal whose
  decoded candidate has the received content hash, and the studio's recovery summary names one proposal waiting for
  review. Role result: the candidate store lists it exactly once, and once the task waits for approval the approval
  inbox shows it.
- Q: How is "without paid regeneration" shown? → A: The transport attempt count stays at 1, the request is not offered
  for retry (it completed), the ledger charged exactly one request, and the role path creates no request at all.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A stored provider result survives the crash (Priority: P1)

The program received and stored the bass specialist's answer and died before showing it. On reopening, the answer is
waiting for review exactly as received; nothing is requested again and nothing is charged again.

**Acceptance Scenarios**:

1. **Given** a kill right after the receipt's COMMIT ran, or after the receipt returned, **When** the song is reopened by
   the studio, **Then** one proposal waits for review with the received content, the request is not offered for retry,
   transport attempts stay 1 and exactly one request is charged.

### User Story 2 - A stored role candidate survives the crash (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a kill before or after the COMMIT of every write transaction of the candidate store, **When** the song is
   reopened, **Then** the candidate exists exactly once or (before its commit) not at all, and the rest of the song is
   unchanged.
2. **Given** a kill after the store returned, **When** the song is reopened and the task moves to waiting approval,
   **Then** the inbox shows that candidate and no request was created.

### User Story 3 - The checks would notice a loss, a duplicate or a resend (Priority: P2)

### Edge Cases

- Kill before the receipt's COMMIT: MG-559 (uncertain request, no candidate).
- A candidate stored while the task is still running is not yet in the inbox (it lists tasks waiting approval); it is in
  the candidate store and appears in the inbox when the task waits for approval.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The test MUST kill a helper at `receipt-committed` (after the COMMIT statement of the receipt ran) and
  `receipt-returned`, and the role-candidate helper before and after the COMMIT of every write transaction of the store
  and after it returned.
- **FR-002**: After a receipt kill the reopened song MUST hold exactly one available proposal whose candidate has the
  received envelope hash; song, versions and locks MUST equal the acknowledged state.
- **FR-003**: The studio reopen MUST make zero transport attempts and report one pending proposal and no pending
  decision; the ledger MUST show exactly one charged request.
- **FR-004**: After a role-candidate kill the candidate MUST exist at most once, and exactly once after the last commit
  ran; the rest of the canonical state MUST equal the acknowledged one.
- **FR-005**: After a kill following the returned store, the reopened candidate MUST have the reported record hash and
  appear in the approval inbox once the task waits for approval; no request MUST exist.
- **FR-006**: Sensitivity checks MUST show that a missing candidate, a resend and a duplicated candidate are reported.
- **FR-007**: Offline, scripted labelled mocks, process-kill simulation labelled.
- **FR-008** (added during implementation, finding F2): the startup scan MUST NOT report a plain request session (one
  without the orchestration session schema) as "could not be read"; a session that claims the orchestration schema but
  cannot be loaded MUST still be reported.
- **FR-009** (added during implementation, finding F3): when the agent stores the same result again after a restart,
  there MUST be exactly one candidate and no second draft branch, also when the process had stopped after creating the
  candidate's draft branch but before committing the candidate version (the empty draft is reused).

### Non-goals

- New candidate storage behaviour; UI refresh code; power cut (MG-351 owner step).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 receipt kill points: result available on reopen, 0 new transport attempts, 1 charged request.
- **SC-002**: Every role-candidate kill: 0 duplicated candidates; candidate present after the last commit.
- **SC-003**: 3 of 3 sensitivity defects reported.

## Assumptions

- Process termination stands for a crash, not a power cut. Scripted results only.
