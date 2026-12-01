# Feature Specification: MG-343 Periodic checkpoint

**Feature Branch**: `worktree-agent-a4960a0418cee0193` (spec directory `343-mg-343-periodic-checkpoint`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-343 Periodic checkpoint: Persist dirty draft and session metadata every 10 seconds while active, configurable within safe bounds. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Simulated clock verifies checkpoints, dirty/error state correct; accepted edits still event-driven. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 "Commit protocol and recovery" item 4 ("every 10 seconds checkpoint dirty
draft/session data, plus stage transitions and close; no timer-only persistence for costly AI outcomes; save failures
are sticky and actionable, pause further paid requests when critical persistence is unavailable"). Builds on MG-328
(unsaved drafts are kept in workspace checkpoints, never as the accepted plan), MG-330 (composer session record kept as
a draft), MG-337 (save status, critical persistence) and MG-342 (manual edits are stored by the event-driven autosave).

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker identified.

- Q: From when is the 10 s interval measured? → A: From the last checkpoint attempt (or from the start of the session
  when none was made yet), not from the last keystroke, so continuous typing still produces one checkpoint per interval.
- Q: Which draft keys are session metadata in the studio? → A: `mgl.source` (MGL editor text), the composer session
  record key used by MG-330, and `session.view` (the selected track of the studio); all are plain draft text.
- Q: Does a successful manual-edit store clear a checkpoint failure? → A: It clears the shared save status (a store
  worked) but the checkpoint's own sticky error stays until a checkpoint succeeds, and the data stays dirty.
- Q: Is a checkpoint written when the studio opens a workspace? → A: Yes, a stage checkpoint marks the start of the
  session (it records the head the session starts from; MG-346 uses it to tell a crash from a normal close).
- Q: Where is the interval configured? → A: As a studio option (default 10 s, bounds 2..60 s); there is no settings UI
  in this feature.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - My unfinished text is kept every few seconds (Priority: P1)

A musician types an MGL plan in the editor (not compiled yet) or works in a composer session. Without pressing
"Save draft", what they typed is kept in the song workspace at most about 10 seconds after they changed it, so a crash
loses at most the last few seconds of draft text.

**Why this priority**: Drafts are not versions; without periodic checkpoints they are lost on a crash.

**Independent Test**: With a simulated clock, change a draft, check nothing is written before 10 s and one checkpoint
holding the text is written at 10 s; keep typing for a minute and check one checkpoint per 10 s, not one per keystroke.

**Acceptance Scenarios**:

1. **Given** a draft changed at time 0, **When** 10 s pass, **Then** exactly one checkpoint holding the new draft exists.
2. **Given** nothing changed, **When** any amount of time passes, **Then** no checkpoint is written.
3. **Given** continuous typing for 60 s, **When** the clock advances, **Then** 6 checkpoints are written (one per 10 s).

---

### User Story 2 - Stage changes and closing are recorded at once (Priority: P1)

When the composer session moves to a new stage (for example from planning to reviewing) or the studio closes, the
current drafts and session data are checkpointed immediately, so the recovery point matches what the musician just saw.

**Why this priority**: Stage boundaries and close are the natural resume points (MG-345, MG-346).

**Independent Test**: Trigger a stage change and a close with and without changes; check checkpoints with reasons
"stage" and "close" exist immediately.

**Acceptance Scenarios**:

1. **Given** a stage change, **When** it happens, **Then** a checkpoint with reason stage is written at once, changed or not.
2. **Given** a close, **When** it happens, **Then** a checkpoint with reason close holding the current drafts is written.

---

### User Story 3 - Saving trouble is visible and pauses paid work (Priority: P1)

If a checkpoint cannot be written (disk full, I/O error), the failure is shown and stays shown until a later
checkpoint succeeds; the unsaved draft stays marked as not yet kept; paid AI requests pause while persistence is
unavailable.

**Why this priority**: A silent checkpoint failure would make recovery promises false.

**Independent Test**: Inject a storage failure at the 10 s checkpoint; check the error state, that the draft is still
dirty, that paid work is paused, and that the next interval's checkpoint clears the error.

**Acceptance Scenarios**:

1. **Given** a failing store, **When** the checkpoint is due, **Then** the error is recorded and sticky, the draft
   stays dirty and critical persistence is reported unavailable.
2. **Given** the store works again, **When** the next interval passes, **Then** a checkpoint is written and the error
   is cleared.

---

### User Story 4 - Accepted edits and AI results never wait for the timer (Priority: P1)

Manual edits keep being stored by the autosave about 500 ms after completion (MG-342), and AI results are stored when
they arrive (MG-339). The periodic checkpoint never creates song versions and refuses to hold AI results.

**Why this priority**: Timer-only persistence of costly AI outcomes or accepted edits would risk losing them for up to
10 seconds.

**Independent Test**: Make an edit and a draft change at time 0: the edit is a stored version at 500 ms while the draft
checkpoint is written at 10 s; checkpoints never add versions; reserved AI-result keys are refused.

**Acceptance Scenarios**:

1. **Given** an edit and a draft change, **When** time passes, **Then** the edit is stored at 500 ms and the
   checkpoint adds no version.
2. **Given** an attempt to put an AI result into the periodic checkpoint, **When** it is made, **Then** it is refused.

### Edge Cases

- Unchanged text set again: not a change, no checkpoint.
- Removing a draft is a change.
- A failed checkpoint is retried only at the next interval (no tight retry loop).
- Read-only workspace (second instance): checkpoints are refused; this is not a storage failure and does not pause paid
  work.
- Interval outside 2..60 s: refused.
- Legacy (non-workspace) mode: no checkpoints (the legacy recovery journal is unchanged).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Draft and session metadata changes MUST mark the data dirty without writing anything at that moment.
- **FR-002**: While dirty, a checkpoint MUST be written once at least the interval (default 10 s, configurable
  2..60 s) has passed since the last checkpoint attempt; while clean, nothing is written.
- **FR-003**: A stage transition (including the start of a studio session on a workspace) and a close MUST each write
  a checkpoint immediately (reasons stage and close), whether or not data is dirty; an explicit "Save draft" writes a
  manual checkpoint.
- **FR-004**: A failed checkpoint MUST keep the data dirty, record a sticky error until the next successful checkpoint,
  and mark critical persistence unavailable (paid requests pause); a read-only refusal is reported but does not pause.
- **FR-005**: Checkpoints MUST NOT create song versions; manual edits remain stored by the event-driven autosave.
- **FR-006**: Keys reserved for AI outcomes (candidate, proposal, result) MUST be refused by the periodic checkpoint.
- **FR-007**: The checkpoint logic MUST be verifiable with a simulated clock and live in the Qt-free core.
- **FR-008**: The studio MUST checkpoint the MGL editor's text and the composer session record through this mechanism
  (periodic while edited, stage on composer stage changes, close on closing) without changing what is restored on open.
- **FR-009**: A successful checkpoint MUST NOT mark manual edits as saved (the save badge's "saved" belongs to versions).

### Non-functional Requirements

- **NFR-001**: Marking dirty is constant-time bookkeeping; at most one checkpoint write per interval while typing.
- **NFR-002**: No network; no Qt in the core logic; checkpoints carry only draft and session text (no credentials or
  paths).
- **NFR-003**: No new control is added; a checkpoint failure is shown through the existing accessible save badge and
  Retry save action of MG-342 (keyboard reachable).

### Key Entities

- **Draft bundle**: the set of named draft texts (MGL source, composer session record, studio view) kept in a
  checkpoint.
- **Checkpoint state**: dirty flag, last attempt time, count of checkpoints and failures, sticky error, last checkpoint.

## Non-goals

- Creating versions, compacting checkpoints or the journal (MG-344), shutdown ordering (MG-345), startup recovery UI
  (MG-346).
- Persisting AI outcomes (handled by MG-339 at receipt).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A changed draft is kept within 10 s (simulated) in 100% of checked runs; a clean session writes 0
  checkpoints over 2 simulated minutes.
- **SC-002**: 60 s of continuous typing produces exactly 6 checkpoints.
- **SC-003**: After an injected failure the error stays visible until the next successful checkpoint (checked at every
  tick), and paid work is paused meanwhile.
- **SC-004**: Over 60 simulated seconds with edits and drafts, the number of versions grows only by the edits stored by
  the autosave.

## Assumptions

- Default interval 10 s (section 5); bounds 2..60 s chosen to avoid write storms and long exposure.
- The studio ticks the scheduler about once a second; due-ness is decided from a monotonic clock.
- Composer session persistence points (persist()) are its stage transitions.
