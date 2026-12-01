# Feature Specification: MG-456 Inline correction

**Feature Branch**: `456-mg-456-inline-correction`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-456 Inline correction: Request targeted revision of proposal with preserved original candidate. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Creates child candidate, not overwrite; lineage and locks. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-455 (proposal detail) and MG-453 (region instructions). Today a
candidate can only be approved, rejected or sent back for revision as a whole. This feature lets the person ask for a
targeted correction of one proposal: a region instruction aimed at the proposal's own music ("raise this passing tone a
whole step", bars 1-1, Bass, the chosen note). The request is stored first. A correction - from offline native
operations in this feature, or later from any engine as an exact note change - becomes a new child candidate of the same
task, against the same song version, linked to its parent. The original candidate is never rewritten: it remains
loadable and approvable exactly as before. Locks and the task's own scope still apply. Only the person asks for
corrections.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: Against which song version is the child prepared? → A: The same base version as the parent, so the child is approvable exactly like the parent (the person's compare-and-commit against that base).
- Q: What is checked, and on which music? → A: The correction must stay inside the instruction on the parent's music (bars, tracks, chosen notes, locks); the combined change of the child against the base must stay inside the task's own scope and pass every lock.
- Q: What if the corrected music equals an existing candidate? → A: Refused as "no change", unless it is the same child of the same parent (idempotent repeat, no second lineage link).
- Q: Which offline corrections exist? → A: Transpose (±24 semitones), velocity (±126), remove, length change (−90%..+300%, capped at the end of the instruction's bars); locked notes are skipped and named.
- Q: Who records what, and when? → A: The person records the request first (stored); the child and its lineage link are stored only after every check passes; a failed correction leaves the stored request and no child.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Correct part of a proposal without losing it (Priority: P1)

The musician selects the proposal's new note, writes "raise it a whole step", chooses Transpose +2 and presses Request
correction. A corrected candidate appears next to the original; the lineage shows "original -> corrected"; both can be
compared and either can be approved.

**Why this priority**: Acceptance - creates a child candidate, not an overwrite; lineage.

**Independent Test**: After the correction the task has two candidates; the parent record, note change and version are
byte-identical to before; one lineage link parent -> child exists; the child has the same task and base and its own
draft branch; the main song is unchanged until the person approves.

### User Story 2 - Corrections respect locks and scope (Priority: P1)

A correction that would change a locked note, touch material outside the instruction, or reach outside the task's
bars is refused with the reason; offline corrections skip locked notes and say so.

**Why this priority**: Acceptance - locks.

**Independent Test**: Matrix of refused corrections (locked note, other track, outside the task's bars, empty, equal to
an existing candidate) stores no child; native corrections list skipped locked notes.

### User Story 3 - Durable history (Priority: P2)

After reopening, every correction request, child candidate and lineage link is listed; the chain from the original to
any correction can be followed.

### Edge Cases

- Repeating the same correction returns the same child (no duplicate lineage link).
- A correction of a correction forms a chain; a correction leading back to an existing candidate is refused.
- Read-only workspace: requests and corrections refused.
- Unknown request or candidate: refused with nothing stored.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Only the person MAY request a correction; the request (parent candidate and instruction) MUST be stored before any correction is produced.
- **FR-002**: The instruction MUST be valid against the parent candidate's music.
- **FR-003**: A correction MUST stay inside the instruction (bars, tracks, chosen notes) on the parent's music and MUST NOT change locked material.
- **FR-004**: The combined change of the child against the base version MUST stay inside the task's scope and pass every lock.
- **FR-005**: The child MUST be stored as a new candidate of the same task and base version; the parent's records MUST remain unchanged and approvable.
- **FR-006**: One lineage link (parent, child, request) MUST be stored per new child; repeats return the existing child.
- **FR-007**: Empty corrections and corrections whose result equals an existing candidate of the task MUST be refused.
- **FR-008**: Offline native corrections (transpose, velocity, remove, length) MUST act on the chosen notes, or all in-scope notes, and skip locked notes, reporting them.
- **FR-009**: Requests, children and lineage MUST be reconstructed from durable records after reopen; lineage chains MUST be followable from the original.
- **FR-010**: The correction panel MUST be keyboard operable with spoken names and state that the original stays unchanged.

### Non-functional Requirements

- **NFR-001**: No provider request is made by this feature; core part has no Qt and no network.
- **NFR-002**: Records contain no credentials, paths or raw provider text.

### Non-goals

- Sending correction requests to Claude or Qwen (routing MG-484/494); generating N variants (MG-457).

### Key Entities

- **Correction request**: parent candidate, instruction, time.
- **Child candidate**: a stored candidate of the same task and base.
- **Lineage link**: parent, child, request.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the fixture, the parent is byte-identical after correction (0 differences) and the child exists with one lineage link.
- **SC-002**: 100% of refused corrections in the matrix store 0 children.
- **SC-003**: After reopen, 100% of requests, children and links are listed.
- **SC-004**: Every correction control is reachable by keyboard and has a spoken name.

## Assumptions

- A child candidate uses the parent's role; its provenance names the engine (e.g. "native-correction:transpose").
- Candidate storage (MG-363), region instructions (MG-453) and the guided/collaborative decisions are reused unchanged;
  their tests remain the regression proof.
- The correction panel is standalone; the proposal detail opens it once the shell hosts both.
