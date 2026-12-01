# Feature Specification: MG-345 Graceful shutdown

**Feature Branch**: `worktree-agent-a4960a0418cee0193` (spec directory `345-mg-345-graceful-shutdown`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-345 Graceful shutdown: Flush committed edits, persist draft and mark active tasks interrupted before close. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Close during generation, save failure and cancellation tests; never erase recovery on unrelated close. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 item 4 ("checkpoint ... plus stage transitions and close"; "save failures
are sticky and actionable"; "resume from committed boundary, no automatic network on reopen"; "cancel stops new
dispatch and preserves prior completed results; late in-flight responses handled explicitly") and section 6 (actual
task states incl. interrupted/uncertain; no automatic sending on reopen). Builds on MG-342 (autosave flush), MG-343
(close checkpoint with drafts), MG-341 (unknown outcomes and explicit retry), MG-357/MG-359 (task lifecycle and the
restart rule: running becomes interrupted, or uncertain when a request may have been sent).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker identified.

- Q: Does closing wait for a running provider request to finish? → A: No. New dispatch is stopped and the composer run is
  cancelled; a request already sent is not waited for and is classified on reopen (uncertain / unknown with an explicit
  retry choice, MG-341). Results received before the close stay saved.
- Q: Which rule marks tasks at close? → A: The MG-357 restart rule recorded by the session service: running becomes
  interrupted, or uncertain when its dispatch intent was recorded; active or paused sessions with moved tasks become
  interrupted; queued tasks and completed sessions are not touched.
- Q: What does "close anyway" after a failure record? → A: Nothing more: no close checkpoint, so the last checkpoint
  stays the session-start (stage) or a timer one and startup recovery sees an unclean session.
- Q: What counts as an unrelated close for the legacy recovery journal? → A: Any studio window that did not itself
  write the journal during this run (for example a second window that never changed anything); such a window leaves
  the journal file untouched.
- Q: Is a workspace refusal of the pending edit (for example locked material) a failure that blocks a clean close? → A:
  No; it is reported, the refused edit is discarded as in MG-342, and the close continues.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Closing keeps everything I did (Priority: P1)

When a musician closes the studio, pending edits are stored, the current drafts and session data are checkpointed and
the close is recorded, in that order, before the window goes away. Reopening shows exactly the last stored version and
drafts.

**Why this priority**: Closing is the most common moment of data loss.

**Independent Test**: Make an edit (pending), change a draft, close; reopen and compare the stored version and drafts
with what was shown; check that the last checkpoint is a close checkpoint at the stored head.

**Acceptance Scenarios**:

1. **Given** a pending edit and a changed draft, **When** the studio closes, **Then** the edit is a stored version, the
   drafts are in a close checkpoint, and that checkpoint names the stored head.
2. **Given** nothing changed, **When** the studio closes, **Then** a close checkpoint is still recorded (the session
   ended normally).

---

### User Story 2 - Closing while the assistant is generating (Priority: P1)

If the studio is closed while role tasks are running, no new requests are started; tasks that were running are marked
interrupted (or uncertain when a request may already have been sent); results already received stay saved; nothing is
resent when the song is reopened.

**Why this priority**: Prevents lost or duplicated paid work and keeps the task map truthful.

**Independent Test**: Create a session with tasks queued, running and running-with-a-sent-request plus a completed
result; close; check the states (queued unchanged, running → interrupted, sent → uncertain), the saved result unchanged,
one transition event per moved task, and that the stand-in sender was never called again.

**Acceptance Scenarios**:

1. **Given** a running task without a sent request, **When** closing, **Then** it becomes interrupted.
2. **Given** a running task whose request may have been sent, **When** closing, **Then** it becomes uncertain, and on
   reopen it is offered for an explicit decision; nothing is resent.
3. **Given** a received, saved result, **When** closing, **Then** it remains available unchanged.
4. **Given** the dispatch stop hook, **When** closing, **Then** it is called before anything else.

---

### User Story 3 - A failed save never closes silently (Priority: P1)

If the pending edit or the close checkpoint cannot be stored, closing reports the failure, does not record a normal
close and keeps everything needed for recovery. The musician may retry, cancel the close, or close anyway; closing anyway
leaves the session marked as not closed normally, so recovery is offered on reopen.

**Why this priority**: A false "closed cleanly" would hide unsaved work from recovery.

**Independent Test**: Inject a storage failure at the edit store and at the close checkpoint; check the result says not
clean, no close checkpoint was written, nothing was deleted, and a later successful close records it.

**Acceptance Scenarios**:

1. **Given** a storage failure on the pending edit, **When** closing, **Then** the result is not clean, no close
   checkpoint exists, and the previous checkpoint and versions are unchanged.
2. **Given** a failure of the close checkpoint, **When** closing, **Then** the result is not clean and the failure is
   reported.
3. **Given** the person cancels the close, **When** they continue working, **Then** nothing was lost and a later close
   can succeed.

---

### User Story 4 - Closing something unrelated never erases recovery (Priority: P1)

Closing a second, read-only window of the same song, closing a different song, or closing a studio window that never
changed anything must not mark another session as closed normally and must not delete another session's recovery
data (workspace checkpoints, or the legacy recovery journal written by another studio window).

**Why this priority**: The acceptance names it explicitly; shared recovery files make this easy to get wrong.

**Independent Test**: Window A writes recovery data; window B (read-only second opener, or a legacy window that never
wrote the journal) closes; A's recovery data is still there and the session is not marked closed.

**Acceptance Scenarios**:

1. **Given** a read-only second window, **When** it closes, **Then** nothing is written to the workspace.
2. **Given** a legacy window that never wrote the recovery journal, **When** it closes, **Then** the journal written by
   another window is left untouched.
3. **Given** a legacy window that wrote the journal itself, **When** it closes cleanly after saving or discarding,
   **Then** it may clear its own journal (existing behaviour).

### Edge Cases

- Close requested twice: the second call writes nothing new except another close checkpoint (idempotent task marks).
- Workspace refused the pending edit (locked/stale): reported; does not block a normal close (the edit could never be
  stored).
- Paused or completed sessions: completed sessions are untouched; running tasks of paused sessions are interrupted.
- Legacy (non-workspace) mode: the existing save/discard/cancel prompt is kept.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Shutdown MUST run in this order: stop new dispatch; store pending manual edits; mark running tasks
  interrupted/uncertain (one transaction per session, each move recorded with a reason); write the close checkpoint with
  the current drafts.
- **FR-002**: The close checkpoint MUST be written only when the edit store and the task marks succeeded; the result
  reports clean only when the close checkpoint was written.
- **FR-003**: Shutdown MUST never delete anything (versions, checkpoints, drafts, tasks, attempts, results, journal
  entries) and MUST never send or resend a request.
- **FR-004**: A failure MUST be reported with its reason and leave recovery possible; the studio offers retry, cancel
  close or close anyway, and "close anyway" never records a normal close.
- **FR-005**: A read-only opener MUST write nothing on close and is never reported as clean.
- **FR-006**: A legacy studio window MUST only clear the shared recovery journal when it wrote that journal itself
  during this run.
- **FR-007**: Tasks queued (not started) MUST stay queued; completed results and decisions MUST stay unchanged.
- **FR-008**: The shutdown logic MUST be in the Qt-free core and testable without a GUI or a provider.
- **FR-009**: A Windows session end (logoff, restart) MUST run the same sequence without any prompt; the studio
  never blocks the session end with a dialog.

### Non-functional Requirements

- **NFR-001**: No network; the dispatch stop is a hook supplied by the host.
- **NFR-002**: Process-level evidence only; no power-cut claim.
- **NFR-003**: Messages contain reasons and counts only (no paths or credentials).
- **NFR-004**: No new dialog: failures reuse the existing keyboard-accessible close prompt (save/retry, close anyway,
  cancel) and the status bar.

### Key Entities

- **Shutdown report**: clean flag, read-only flag, edit store outcome, moved tasks (id and new state), sessions marked
  interrupted, close checkpoint, failures in order.

## Non-goals

- The startup recovery browser (MG-346); backups (MG-347+); killing in-flight network requests (they are classified on
  reopen by MG-341).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of tested closes with pending work, reopening shows the same stored version and drafts as before
  closing.
- **SC-002**: Closing during generation moves 100% of running tasks to interrupted or uncertain, leaves queued tasks and
  saved results unchanged, and causes 0 additional requests.
- **SC-003**: With an injected storage failure, 0 normal-close records are written and 0 records are deleted.
- **SC-004**: Closing an unrelated (read-only or never-writing) window leaves another window's recovery data byte-for-byte
  unchanged.

## Assumptions

- The task restart rule of MG-357 (running → interrupted, or uncertain when a dispatch may have been sent) is the right
  rule for a close as well; the recorded reason says the studio was closed.
- Composer session runs are cancelled before shutdown; their own session record is persisted by MG-330/MG-343.
