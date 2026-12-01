# Feature Specification: MG-342 Manual edit autosave

**Feature Branch**: `worktree-agent-a4960a0418cee0193` (spec directory `342-mg-342-manual-edit-autosave`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-342 Manual edit autosave: Commit completed user edits with short debounce (target 500 ms), no write per mouse move. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Drag previews remain transient, saved badge reflects actual durable revision. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 "Commit protocol and recovery" item 4 (user gestures commit immediately
after completion or after a short ~500 ms debounce; always indicate pending vs committed; save failures are sticky and
actionable and pause further paid requests while critical persistence is unavailable) and section 7 (autosave state
always visible). Builds on MG-327 (each studio gesture is a request on the single compare-and-commit path) and MG-337
(save-status model that reaches "saved" only after a successful commit; sticky failure; critical persistence flag).

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker identified.

- Q: What does one undo revert after a burst of edits was stored as one version? → A: The whole stored version (the
  burst). Undo works on stored versions only (MG-327 bridge); a debounce of 0 keeps one undo step per edit.
- Q: Which revision token does the studio report while an edit is pending? → A: Reading the token stores the pending
  edit first (one flush), so the token always names the version that is shown; if that store fails the token of the
  stored head is returned and anything prepared against it is refused as stale after the next store, never silently
  merged. (Revised during implementation: assistants and the workbench read the token to prepare work.)
- Q: Does a failed store retry by itself? → A: No timer retry. The next completed edit, the Retry action, or an action
  that must store first (undo, approve, close) tries again; the failure stays shown until a store succeeds.
- Q: Is a workspace refusal shown in the badge? → A: The badge returns to the state of the stored head (saved or no
  changes) and the refusal reason is reported through the existing studio error message; it is not a save failure.
- Q: Can more than one preview be active? → A: No. Beginning a preview replaces any previous preview; completing or
  cancelling ends it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - My finished edits are kept without pressing Save (Priority: P1)

A musician working in a song workspace moves, adds or deletes notes. Shortly after each edit is finished (the mouse is
released, the key press completed, the value committed) the change is stored as a version of the song. A quick burst of
edits (for example holding an arrow key to nudge a note) is stored as one version once the burst pauses, not as dozens.

**Why this priority**: Losing finished work is the most damaging failure; the musician should not need to think about
saving.

**Independent Test**: Make one edit, advance a simulated clock past the debounce and check one new version exists with
that content; make ten edits 100 ms apart and check exactly one version is stored after the pause.

**Acceptance Scenarios**:

1. **Given** a song with no pending changes, **When** the musician completes one edit and 500 ms pass without another
   edit, **Then** exactly one new version holding the edit is stored.
2. **Given** a burst of edits each less than 500 ms apart, **When** the burst stops, **Then** one version holding the
   final state is stored after the pause.
3. **Given** edits that keep arriving without a pause, **When** the maximum delay (2 seconds after the first unsaved
   edit) is reached, **Then** the pending state is stored even though edits continue.

---

### User Story 2 - Dragging shows a preview but writes nothing until I let go (Priority: P1)

While a note is being dragged or resized, the studio shows where it would land. No version, checkpoint or other write
happens during the drag. Releasing the mouse completes the edit (which is then saved as in Story 1); pressing Escape or
otherwise cancelling discards the preview and leaves the song as it was.

**Why this priority**: Writing per mouse move wastes storage, floods history and makes the saved state meaningless.

**Independent Test**: Begin a preview, update it 500 times, advance the clock by minutes, and check the number of
stored versions and the save state are unchanged; cancel and check the shown song equals the stored song.

**Acceptance Scenarios**:

1. **Given** a drag in progress, **When** the preview is updated any number of times and time passes, **Then** nothing
   is written and the save badge does not say there are unsaved changes because of the preview.
2. **Given** a drag in progress, **When** it is cancelled, **Then** the shown song is the last stored or pending song
   and nothing is written.
3. **Given** a drag in progress, **When** the mouse is released, **Then** the result becomes a completed edit and is
   saved after the debounce.

---

### User Story 3 - The save badge tells the truth (Priority: P1)

A badge in the studio always shows one of: no changes, unsaved changes (waiting to be stored), saving, saved (naming the
stored version), or save failed (with the reason and a Retry action). "Saved" is shown only after the version is
actually stored and names that stored version; it is never shown while changes are still pending.

**Why this priority**: The musician must be able to trust the badge before closing, exporting or asking an assistant to
work.

**Independent Test**: Drive the autosave through pending, saving, saved and a simulated storage failure and check the
badge state and text at every step against the stored versions.

**Acceptance Scenarios**:

1. **Given** a completed edit not yet stored, **When** the badge is read, **Then** it says unsaved changes.
2. **Given** the edit was stored as version N, **When** the badge is read, **Then** it says saved and names version N,
   which equals the stored head of the song.
3. **Given** storing failed, **When** the badge is read, **Then** it says save failed with the reason and offers Retry;
   the edit is still shown and still pending; further paid assistant requests are paused until a later store succeeds.

---

### User Story 4 - Undo, approvals and closing never lose pending edits (Priority: P2)

Before an undo, redo, approval of an assistant or workbench result, plan compile, export or close, any pending edit is
stored first, so the action works on the version the musician sees.

**Why this priority**: Without this, an undo could skip an unsaved edit or an approval could silently drop it.

**Independent Test**: Make an edit, undo immediately (before the debounce) and check the edit was stored and then undone
as separate versions.

**Acceptance Scenarios**:

1. **Given** a pending edit, **When** undo is invoked, **Then** the pending edit is stored first and the undo then
   reverts it.
2. **Given** a pending edit, **When** the studio is closed, **Then** the pending edit is stored before closing (or, if
   storing fails, the failure is reported and closing does not claim the song was saved).

---

### Edge Cases

- A stored edit that the workspace refuses (it changes locked material, the song was changed elsewhere, the workspace is
  read-only): the pending edit is discarded, the shown song returns to the stored head, the refusal reason is reported,
  and this is not a storage failure (paid work is not paused).
- A completed edit that leaves the song exactly as stored: nothing is written; the badge returns to its previous state.
- Storage failure (disk full, I/O error, busy past timeout): the pending edit is kept, the failure is sticky until a
  later store succeeds, and no automatic retry loop runs; the next completed edit or the Retry action tries again.
- A preview begun while an edit is pending: the pending edit keeps its schedule; the preview is not part of it.
- A second preview begun while one is active replaces it (only one preview exists at a time).
- Legacy (non-workspace) mode: unchanged behaviour (in-memory document, recovery journal); the badge shows unsaved
  changes / no unsaved changes and never names a stored version.
- Debounce set to zero: each completed edit is stored at once (the MG-327 behaviour).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A completed edit in a song workspace MUST be stored as a version on the single compare-and-commit path no
  later than the debounce delay (default 500 ms, configurable 0..2000 ms) after the last completed edit, and no later
  than the maximum delay (default 2000 ms, at least the debounce, at most 10000 ms) after the first unsaved edit.
- **FR-002**: Consecutive completed edits within the debounce window MUST be stored together as one version whose
  content is the final state and whose label lists the edits (bounded length).
- **FR-003**: Previews (drag, resize, any in-progress gesture) MUST NOT write anything, MUST NOT mark the song as having
  unsaved changes and MUST be discardable without effect.
- **FR-004**: The save status MUST distinguish clean, pending, saving, saved and failed, MUST reach saved only after the
  store reported success, and when saved MUST name the stored version, which equals the stored head.
- **FR-005**: A storage failure MUST keep the pending edit, MUST be sticky until a later store succeeds, MUST mark
  critical persistence unavailable (so paid requests pause, MG-337) and MUST offer an explicit retry; no automatic
  retry loop.
- **FR-006**: A refusal by the workspace (locked, stale, read-only, not permitted, invalid) MUST discard the pending edit,
  restore the shown song to the stored head, report the reason and MUST NOT be treated as a storage failure.
- **FR-007**: Undo, redo, approval, plan compile, export and close MUST store any pending edit before acting.
- **FR-008**: The studio MUST show the save status in a visible, accessibly named badge with a keyboard-reachable Retry
  action when failed.
- **FR-009**: The autosave logic MUST be testable with a simulated clock (no real waiting) and MUST be part of the
  Qt-free core.
- **FR-010**: Existing behaviour MUST be preserved: legacy mode unchanged, and a debounce of zero keeps one version per
  completed gesture.

### Non-functional Requirements

- **NFR-001**: No write occurs per mouse move: zero writes during any preview regardless of its length.
- **NFR-002**: Scheduling and preview updates do no storage work (constant-time bookkeeping only).
- **NFR-003**: No network access; core code links no Qt.
- **NFR-004**: Badge text and version labels contain only edit labels, version numbers and error messages from the
  workspace: no file paths, credentials or account data.

### Key Entities

- **Pending edit**: the shown song state that is complete but not yet stored, the edit labels, the time of the first and
  last completed edit.
- **Preview**: a transient song state shown during an in-progress gesture; never stored.
- **Save status (badge)**: state, the stored version it names, the sticky failure reason.

## Non-goals

- Periodic checkpoints of drafts and session data (MG-343), WAL maintenance (MG-344), shutdown sequencing (MG-345) and
  startup recovery (MG-346).
- Hardware-level or power-cut durability claims.
- Merging concurrent edits from another writer (a stale edit is refused, as in MG-327).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a simulated session of 1 edit, the edit is stored within 500 ms of completion (simulated time).
- **SC-002**: A burst of 10 edits 100 ms apart produces exactly 1 stored version; 500 preview updates produce 0 writes.
- **SC-003**: At every step of a scripted session (edit, debounce, store, failure, retry) the badge state matches the
  stored head: "saved" appears only when its named version is the stored head (100% of checked steps).
- **SC-004**: After a simulated storage failure the pending edit is still shown and is stored by Retry (1 version).

## Assumptions

- Default debounce 500 ms and maximum delay 2000 ms (documented defaults; configurable within bounds).
- The studio uses a debounce of 500 ms when attached to a workspace; programmatic callers and existing tests keep a
  debounce of 0 (store at once), preserving MG-327 behaviour.
- "Completed edit" is the end of a gesture as reported by the editor (mouse release, completed key press, committed
  field value); the editor already applies edits only on release (MG-327 piano roll).
