# Feature Specification: MG-562 Crash during manual edit

**Feature Branch**: `worktree-agent-a1f399a845d2cfd9a` (spec directory `562-mg-562-crash-during-manual-edit`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-562 Crash during manual edit: Kill during drag, debounce and acknowledged commit. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Transient work loss bounded and clearly distinguished; acknowledged edits recovered. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 4 (layered piano roll: drag state is transient, one gesture commits one edit,
no database write per mouse event) and section 5 item 4 (gestures commit after completion or a short ~500 ms debounce;
always indicate pending vs committed). Reuses the MG-558 fault-injection harness, the MG-342 manual-edit autosave
(debounce 500 ms, maximum delay 2000 ms as in the studio window), the MG-337 save badge, the SQLite statement hook and
the studio startup (MG-346). The studio document is driven through its public API only (another agent is changing its
undo grouping).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals.

- Q: Which work may be lost? → A: Only work that was never acknowledged: a drag preview (never stored) and a completed
  edit still inside the autosave window. Acknowledged work is an edit for which the store returned (badge "Saved").
- Q: How is the loss "bounded"? → A: By the autosave maximum delay (2000 ms): an edit older than that is stored by the
  autosave timer; the test kills once after 2600 ms of event processing and requires the edit on reopen.
- Q: How is the loss "clearly distinguished"? → A: At the moment of the kill the badge read "Unsaved changes" (pending)
  for the debounce point and named the stored version for the drag point; after reopening the stored version is shown.
- Q: Which kill points inside the acknowledged commit? → A: Before and after every statement of the edit's write
  transaction (counted in a dry run), plus once after the store returned.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Acknowledged edits come back after a crash (Priority: P1)

**Acceptance Scenarios**:

1. **Given** an edit whose save was acknowledged, **When** the program is killed and the song reopened, **Then** the
   studio shows that edit, with exactly one version for it.

### User Story 2 - Unsaved work is lost only within a known, visible bound (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a drag in progress, **When** the program is killed, **Then** reopening shows the last stored version; the
   preview was never stored and was never marked as saved.
2. **Given** a completed edit inside the autosave window, **When** the program is killed, **Then** reopening shows the
   previous stored version and the badge had said "Unsaved changes" at the time.
3. **Given** a completed edit older than the maximum delay, **When** the program is killed, **Then** reopening shows it.

### User Story 3 - A crash inside the save is all or nothing (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a kill at any statement of the edit's write transaction, **When** the song is reopened, **Then** the head
   is the previous version or the edit, never anything else; the edit exactly when the COMMIT statement had run.

### User Story 4 - The checks would notice a loss, a duplicate or a lock change (Priority: P2)

### Edge Cases

- No event loop runs in the debounce kill, so the timer cannot store the edit before the kill (deterministic).
- Locks: a locked track and a locked note stay locked and unchanged through every kill.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The test MUST kill a helper that drives the studio document at `drag`, `debounce`, `debounce-elapsed`,
  every statement of the edit's write transaction (before and after) and `acked`.
- **FR-002**: Reopening MUST use the studio's startup; the shown music, the version count, locks and locked material
  MUST match the expectation of the kill point (A = last acknowledged edit, C = the new edit).
- **FR-003**: Drag and debounce kills MUST show A; the helper MUST have reported the preview not pending (drag) and the
  badge "Unsaved changes" with the edit pending (debounce).
- **FR-004**: The debounce-elapsed and acked kills MUST show C with one more version.
- **FR-005**: Statement kills MUST show A or C, C exactly after the COMMIT statement ran.
- **FR-006**: Sensitivity checks MUST show that a lost acknowledged edit, a duplicated version and a changed lock are
  reported.
- **FR-007**: No window on screen (offscreen platform); process-kill simulation labelled; no provider.

### Non-goals

- Changing the autosave, the document undo grouping or the badge; power cut (MG-351 owner step).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 acknowledged points (debounce-elapsed, acked) recover the edit: 0 acknowledged edits lost.
- **SC-002**: Transient loss limited to the preview and the pending edit (at most the 2000 ms maximum delay), each
  marked as not saved at the time.
- **SC-003**: Every statement kill: 0 partial or duplicated versions.
- **SC-004**: 3 of 3 sensitivity defects reported.

## Assumptions

- Process termination stands for a crash, not a power cut.
- Simulated timing uses the real Qt event loop for 2600 ms in the helper; host load can delay timers but not make them
  fire early.
