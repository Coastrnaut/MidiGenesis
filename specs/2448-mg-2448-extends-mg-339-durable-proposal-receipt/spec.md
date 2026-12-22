# Feature Specification: MG-2448 Extends MG-339 Durable proposal receipt

**Feature Branch**: `feat/r7-g132-roles` (spec folder `2448-mg-2448-extends-mg-339-durable-proposal-receipt`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2448 Extends MG-339 Durable proposal receipt. Rule-8 residual after MG-339 (source R8-175; units CX012-0241, CX013-0158, codex-wave-009:295). AC-1: candidate base assertion; pre/post score identity for timed-out edit (show whether timed out edit landed @ revision-record, test backlog.r8_175.ac01). AC-2: Original marker resolves to matching immutable version; generic latest-head recovery is narrower (restore exactly one candidate after interrupted write @ candidate-inbox, test backlog.r8_175.ac02)."

**Dependency and data ownership**: Extends MG-339 (pass). MG-339 stores a validated result (proposed version, candidate,
pending proposal, attempt outcome, task status, event) in one transaction and marks a dispatched request without a
stored candidate uncertain on recovery. What it does not answer is the musician's question after a timeout or crash:
did the edit land on my song? This feature adds a read-only landing report for one request and a read-only restore of
its candidate with the Original marker resolved to the exact stored version. Both read stored records only: they store
nothing, never dispatch, retry or resend a request and contact no provider. MG-339's recording and recovery are unchanged.

## Clarifications

### Session 2026-12-22

Autonomous run (group agent rules): documented reversible defaults, not owner approvals.

- Q: Which branch is the landing judged on? → A: The branch of the task's session (its base version's branch); the caller names it, and a branch other than the base version's branch is refused (ws.landing.branch).
- Q: How far back is the branch searched for a landed version? → A: From the head along first parents until the task's base version (exclusive); if the base is not reached, the whole first-parent chain is searched and the report notes that the base is not an ancestor of the head.
- Q: Which request states may be reported? → A: Every state; the landing rule does not depend on the request state, which is shown beside it (MG-341 outcome name) for context only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Did my timed-out edit land? (Priority: P1)

A request to an agent timed out or the studio stopped while it was in flight. The musician asks whether that edit
landed on the song. The report says one of: landed (naming the version), received but not landed (a candidate waits for
the person's decision), not landed and the song is unchanged since the request was made, or not landed and the song has
changed by other edits. It shows the version the request was based on and whether the song's notes now are identical to
the notes of that version.

**Why this priority**: AC-1 (show whether a timed-out edit landed, candidate base assertion, pre/post score identity).

**Independent Test**: Fixture requests: one timed out with nothing stored (uncertain after recovery) and the song
unchanged; the same after a manual edit; one received and waiting; one received and approved. Each report state equals
the oracle; a stored candidate whose base differs from its task's base is refused. Planted fault: MG-339's view (the
request's state alone; completed means landed) gives a wrong state, so the check fails.

**Acceptance Scenarios**:

1. **Given** a dispatched request marked uncertain by recovery and no edits since, **When** the report is made, **Then** it says not landed, song unchanged, and the pre and post scores are identical.
2. **Given** the same request after a manual edit of the song, **When** the report is made, **Then** it says not landed, song changed by other edits.
3. **Given** a received request whose candidate waits for the person, **When** the report is made, **Then** it says received, not landed.
4. **Given** a received request whose candidate the person approved, **When** the report is made, **Then** it says landed and names the version whose notes equal the candidate's.
5. **Given** a stored candidate whose base version differs from its task's base, **When** the report is made, **Then** it is refused with a base-mismatch error.

### User Story 2 - Exactly one candidate, with its true Original (Priority: P1)

After a crash while a result was being written, the candidate inbox restores the request's result: none when the write
did not complete (the request is then uncertain), exactly one when it did. The candidate's Original marker (the version
it was proposed against) opens that exact stored version, checked by its hash, never whatever the song's latest head is.

**Why this priority**: AC-2 (restore exactly one candidate after an interrupted write; Original resolves to the
matching immutable version; latest-head recovery is narrower).

**Independent Test**: An injected commit failure leaves zero candidates and recovery marks the request uncertain; a
committed receipt, reopened, restores exactly one candidate whose Original resolves to its base version (hash
verified) after two later edits moved the head. Planted fault: an Original resolved to the latest head fails the check.

**Acceptance Scenarios**:

1. **Given** a receipt whose commit failed, **When** the candidate is restored, **Then** zero candidates are found and the request is uncertain after recovery.
2. **Given** a committed receipt and a reopened workspace, **When** the candidate is restored, **Then** exactly one candidate is found with its proposed version's hash verified.
3. **Given** later edits that moved the head, **When** the Original is resolved, **Then** it is the candidate's base version with its stored hash, not the head.

### Edge Cases

- Unknown request: refused (not found), nothing stored.
- A request that was never sent (intent only): not landed, song unchanged or changed by the same pre/post rule.
- A rejected candidate: received, not landed.
- An approved candidate whose version was later undone: still landed (a version on the branch after the base has its notes); the report names it.
- A damaged stored version (hash mismatch): the restore is refused with the store's corruption error.
- Read-only workspace: both work.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The landing report MUST name the request, its task, the task's base version, the branch head version and whether the head's notes are identical to the base's (pre/post score identity).
- **FR-002**: When a candidate is stored for the request, its base version MUST equal its task's base version; otherwise the report and the restore MUST be refused (base mismatch).
- **FR-003**: The state MUST be: landed when a version on the branch, reached from the head along first parents before the base version, has notes identical to the candidate's proposed notes (naming the newest such version); else received-not-landed when a candidate is stored; else not-landed-unchanged when the head's notes equal the base's; else not-landed-changed.
- **FR-003a**: The report MUST refuse a branch other than the base version's branch (ws.landing.branch) and MUST note when the base version is not a first-parent ancestor of the head.
- **FR-004**: The report MUST give a plain sentence for its state that never claims a landing the records do not show.
- **FR-005**: The restore MUST return how many candidates are stored for the request (0 or 1) and, for one, the candidate, its proposed version (hash verified) and its Original: the stored base version with its recorded hash.
- **FR-006**: Both MUST store nothing, dispatch nothing, resend nothing and contact no provider.

### Non-functional Requirements

- **NFR-001**: Part of the Qt-free core; no network.
- **NFR-002**: MG-339's tests pass unchanged.

### Non-goals

- Deciding a pending request, retrying it, repairing damaged records, showing a diff of notes.

### Key Entities

- **Landing report**: request, task, base version, head version, score identity, candidate (optional), landed version (optional), state, sentence.
- **Restored candidate**: count, candidate, proposed version hash, Original version and hash.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 fixture states equal the oracle and the base mismatch is refused.
- **SC-002**: 0 candidates after an interrupted write, exactly 1 after a committed one; the Original equals the base version in 100% of fixture cases after the head moved.
- **SC-003**: Both planted faults are caught.
- **SC-004**: 0 records or events are created by either function.

## Assumptions

- "Timed out" covers requests left dispatched or marked uncertain; their outcome is classified by MG-341.
- "Landed" is judged by note content (score), not by plan, locks or constraints.
- The Original marker is the candidate's base version.
