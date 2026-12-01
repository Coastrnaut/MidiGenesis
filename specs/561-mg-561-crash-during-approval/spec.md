# Feature Specification: MG-561 Crash during approval

**Feature Branch**: `worktree-agent-a1f399a845d2cfd9a` (spec directory `561-mg-561-crash-during-approval`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-561 Crash during approval: Kill around atomic commit boundary. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Either old or new head, never half-applied; no acknowledged lost commit. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 item 3 (approval validates against the current revision, locks and
constraints and commits score, plan state, revision node, decision, branch head and event in one transaction; publish
after commit). Reuses the MG-558 fault-injection harness, MG-363 candidates, the MG-454 approval inbox and guided mode
(MG-367), the SQLite statement hook used by MG-351, and the studio startup (MG-346).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals.

- Q: What is "around the atomic commit boundary"? → A: Before and after every statement of every write transaction the
  approval performs (counted in a dry run; the final COMMIT included), plus once after the approval returned.
- Q: What are "old" and "new" heads as whole states? → A: Old: previous head content, version count, decision count,
  task statuses, and the candidate waiting in the inbox. New: the candidate's content as head, one more version, the
  decision recorded, the task statuses of a completed approval, and the item gone from the inbox.
- Q: How is "no acknowledged lost commit" decided across kills? → A: The kill after the approval returned must show the
  new state, and along the ordered kill points no point after one that showed the new state may show the old one.
- Q: What does the person do after an old-state reopen? → A: Approve again from the inbox; that must give exactly the new
  state (one version, no duplicate).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An approval interrupted by a crash is all or nothing (Priority: P1)

The musician approved the bass specialist's candidate and the program died while saving the approval. On reopening, the
song is either exactly as before (the candidate still waiting, approvable again) or exactly approved; never a song that
changed without the decision being recorded, or the reverse.

**Acceptance Scenarios**:

1. **Given** a kill at any statement of the approval, **When** the song is reopened (raw and through the studio),
   **Then** it shows exactly the old or exactly the new whole state, with locks unchanged.
2. **Given** an old-state reopen, **When** the musician approves again, **Then** exactly the new state results.

### User Story 2 - An acknowledged approval is never lost (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a kill after the approval returned, **When** the song is reopened, **Then** the new state is shown.
2. **Given** the ordered kill points, **Then** no point after a new-state outcome shows the old state.

### User Story 3 - The checks would notice a half-applied or duplicated approval (Priority: P2)

### Edge Cases

- A stale approval (main moved) is refused by the existing MG-454 rules; not repeated here.
- The process is killed while the statement hook blocks inside an open write transaction; the next open discards the
  uncommitted transaction (SQLite recovery).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A dry run MUST enumerate every statement of every write transaction of the approval.
- **FR-002**: The test MUST kill the helper before and after each enumerated statement and after the approval returned.
- **FR-003**: After each kill the reopened song MUST equal exactly the old or exactly the new whole state (head content,
  versions, decisions, task statuses, inbox), raw and after the studio reopen; locks and locked material MUST be
  unchanged.
- **FR-004**: The kill after the approval returned MUST give the new state; the ordered outcomes MUST be monotonic (no
  old after new).
- **FR-005**: After an old-state reopen the person's approval MUST give exactly the new state.
- **FR-006**: The studio reopen MUST make zero transport attempts.
- **FR-007**: Sensitivity checks MUST show a half-applied state, a lost approval, a duplicated version and a changed lock
  are reported.
- **FR-008**: Process-kill simulation labelled; no provider involved.

### Findings recorded during implementation

- **F4 (fixed after the lead's decision)**: the approval was not one transaction. The person's commit of the candidate
  content, the task move and the decision record with its event were separate transactions, so a kill after the version
  committed left the new head without the task move and decision ("half-applied"), contrary to autocreator.md section 5
  item 3. **FR-010**: the approved version, the task move and the decision record MUST be stored in ONE transaction.
  Fixed by an optional same-transaction write hook on the shared compare-and-commit path (ChangeRequest
  `alsoInTransaction`, passed through DocumentBridge::commitEnvelope, acceptStoredCandidate and approveCandidate) and
  SessionService::transitionIn; lock checks, stale refusal and permissions are unchanged and every other caller passes
  no hook (unchanged behaviour). The sweep now requires zero half-applied kill points.
- **F4b (fixed here)**: between the task move and the decision record a kill left an approved task with no decision
  record and no repair path (the inbox no longer lists it). **FR-009**: the task move and the person's decision record
  MUST be stored in one transaction. Fixed in SessionService::transition (optional same-transaction writes) and
  decideCandidate (guided, collaborative and autonomous modes share it). After the fix every half-applied outcome is
  completed by the person's repeat from the inbox without a second version.

### Non-goals

- Changing the approval transaction; power cut (MG-351 owner step); concurrent edits (MG-565).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every kill point: 0 half-applied outcomes.
- **SC-002**: 0 lost acknowledged approvals (ack kill new; monotonic sequence).
- **SC-003**: Every old-state reopen: approving again gives exactly one new version.
- **SC-004**: 4 of 4 sensitivity defects reported.

## Assumptions

- Process termination stands for a crash, not a power cut.
