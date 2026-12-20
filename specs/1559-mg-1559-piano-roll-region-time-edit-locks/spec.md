# Feature Specification: Time locks and edit locks on piano roll regions

**Feature Branch**: `feat/g-pianoroll`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-1559 (CAP-0192, split part 4; actor musician; artifact piano roll). AC-6: In a time-locked region a move
is refused while a velocity change is accepted; in an edit-locked region the reverse holds; each refusal names the
lock. AC-7 (merged into AC-6): a move out of the region is refused. Test `backlog.cap_0192.ac06_time_and_edit_locks`.

## Clarifications

### Session 2026-12-20

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: Is a pitch change a "move" that a time lock refuses? → A: No. A time lock protects when and how long notes sound; pitch belongs to the edit lock.
- Q: Does an edit lock judge a note by where it was or where it ends up? → A: Both: a note that sounds in the range before or after the change keeps its pitch, velocity, articulation and motif.
- Q: Where can the musician choose the kind of lock? → A: In the region lock panel (a "Protects" choice); the CLI and MGL keep adding full locks for now, and every path enforces all three kinds.
- Q: What does the refusal say? → A: The existing lock refusal, with the item written as "region:rl1 (time lock; reason: ...)" or "(edit lock; reason: ...)"; full locks keep today's wording.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Keep the timing, still shape the dynamics (Priority: P1)

A musician has a drum fill whose timing is exactly right. They put a time lock on its bars. In the piano roll they can
still change the velocity of each hit, but moving, lengthening, shortening, adding or deleting a note there is refused
with a message that names the lock and its reason.

**Why this priority**: today a region lock protects everything, so a person who only wants the groove kept cannot touch
the dynamics without unlocking.

**Independent Test**: lock a range for time, change a velocity (accepted), move a note inside and out of the range
(both refused, message names the lock).

**Acceptance Scenarios**:

1. **Given** a time lock on bars 1-2, **When** the velocity of a note in bar 1 is changed, **Then** the change is kept.
2. **Given** the same lock, **When** a note in bar 1 is moved within bar 1 or out of the region, or its length changed,
   **Then** the change is refused and the message names the lock (its id, "time lock" and the reason).

### User Story 2 - Keep the notes, still move them (Priority: P1)

A musician has a phrase whose pitches and dynamics are approved but whose placement may still be nudged. They put an
edit lock on its bars: moving and resizing the notes is accepted, changing pitch or velocity, adding or deleting a note
is refused with a message that names the lock.

**Independent Test**: lock a range for edits, move a note (accepted, also out of the range), change its velocity
(refused, message names the lock).

**Acceptance Scenarios**:

1. **Given** an edit lock on bars 1-2, **When** a note in bar 1 is moved (also out of the region), **Then** the move is
   kept.
2. **Given** the same lock, **When** the velocity of a note in bar 1 is changed, **Then** the change is refused and the
   message names the lock (its id, "edit lock" and the reason).

### User Story 3 - Choose the kind of lock (Priority: P2)

In the region lock panel the musician chooses what the lock protects: everything (as today), time only, or edits
only; the lock list says which.

**Acceptance Scenarios**:

1. **Given** the panel, **When** a range lock is added with "Time only", **Then** the list line says it is a time lock
   that protects note timing.

### Edge Cases

- Existing locks (no choice made) protect everything exactly as before; their stored form is unchanged byte for byte.
- A time or edit lock protects notes only; asking for one on chords (chord scope) is refused with a message.
- A note moved INTO a time-locked region from outside is refused (it changes the region's timing); a note moved into an
  edit-locked region is accepted (pitch and velocity unchanged).
- Adding or deleting a note in either kind of region is refused (both its timing and its content change).
- Pitch changes in a time-locked region are accepted (pitch is not timing).
- Other paths that only know "notes are locked here" (merging, generation into locked bars) keep treating a time or edit
  lock as a full note lock: they refuse more, never less.
- Undo of a refused change: nothing to undo; the song is unchanged.
- A note "sounds in the range" by the MG-443 rule: its sounding interval [start, start + max(length, 1)) overlaps the
  lock's half-open range [start, end).
- Notes on tracks the lock does not cover are never protected by it.
- Stored locks that cannot be read still refuse every change until removed (unchanged MG-443 behaviour).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A region lock MUST have a kind of protection: everything (default), time, or edit.
- **FR-002**: A time lock MUST refuse any change to the start or length of a note sounding in its range, and any added
  or removed note there, and MUST accept changes of velocity, pitch and other note attributes.
- **FR-003**: An edit lock MUST refuse any change to the pitch, velocity, articulation or motif of a note that sounds
  in its range before or after the change, and any added or removed note there, and MUST accept changes of start and
  length.
- **FR-004**: A refusal MUST name the lock: its id, the kind ("time lock" or "edit lock") and the person's reason.
- **FR-005**: Time and edit locks MUST protect notes only; a request for one on chords or controller events MUST be
  refused with a message.
- **FR-006**: Locks without a chosen kind MUST be stored and checked exactly as before.
- **FR-007**: The lock MUST be enforced on every path that changes a song (the shared lock check), not only in the
  piano roll; only the person may add or remove it.
- **FR-008**: The region lock panel MUST offer the three kinds and its list MUST say which kind each lock is.

### Key Entities

- **Region lock**: range, tracks, protected kinds, reason, scope, and now the kind of protection (everything, time,
  edit).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the acceptance check, 100% of moves, resizes, additions and deletions in a time-locked region are
  refused and 100% of velocity changes accepted; the reverse for an edit-locked region (moves and resizes accepted,
  velocity and pitch changes, additions and deletions refused).
- **SC-002**: Every refusal message contains the lock id, its kind and its reason.
- **SC-003**: Songs with existing region locks keep identical stored bytes (a lock without a chosen kind is written in
  the seven-field MG-443 form) and identical check results.

## Assumptions

- "Move" means a change of a note's start (and, for resize, its length); a pitch drag is an edit, not a move.
- The roll sends each edit through the existing edit path and the Song Workspace Service checks locks as today; no
  contract of the service changes.
