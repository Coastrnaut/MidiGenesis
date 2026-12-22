# Feature Specification: Edit impact review (MG-3314)

**Feature Branch**: `feat/g-runs-3` (group branch)

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-3314: full-review group DRAFT-W3, seven asks no batch row carried (CX007-0066,
CX011-0076, CX015-0092, CX015-0244, CX016-0059, CX016-0060, CX016-0089). AC-1 largely met by MG-500; build event delta
counts, non-target changes, ensemble side effect and reject keeps selection (AC-2..AC-5)."

The seven asks, in short: compare every interior event, not a summary, so an edit that keeps the note count but swaps
velocities is seen (CX007-0066, CX015-0092); audition the before and after with the same instrument, gain and position
(CX011-0076, met by MG-500); a change must leave non-target and locked units unchanged and say when it did not
(CX015-0244, CX016-0059); a person working by keyboard rejects a proposal without losing their selection (CX016-0060);
an edit that makes one track double another (same notes in unison or octaves) is a side effect to name (CX016-0089).

## Clarifications

### Session 2026-12-21

- Q: When is a moved note inside the target? → A: When its before or its after side is on a target track and starts
  inside the range; only a note with both sides outside is a non-target change.
- Q: What makes a controller event "changed" rather than removed and added? → A: Same track, tick, type and number (a)
  with a different value (b); everything else is removed plus added.
- Q: Does a doubling need the notes to overlap beyond the shared onset? → A: No: same onset tick and pitch equal or a
  multiple of 12 apart is a doubling; length is not considered.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Exact event counts per track (Priority: P1)

A person reviewing an edit sees, per track, how many notes were added, removed and changed, how many changed in each
field (onset, length, pitch, velocity, articulation, lock), and how many controller events were added, removed and
changed. Swapping the velocities of two notes counts two velocity changes, even though the note count and the velocity
total are unchanged.

**Acceptance Scenarios**:

1. **Given** a song and an edit that swaps the velocities of two notes, **When** the impact is computed, **Then** the
   track shows 2 changed notes, 2 velocity changes, 0 added, 0 removed.
2. **Given** an edit that adds one sustain controller event and changes one pitch, **Then** the counts show 1 controller
   added and 1 pitch change, and every other count is 0.
3. **Given** a planted reviewer that compares only note counts and velocity totals, **Then** the check refuses it on the
   velocity-swap case.

### User Story 2 - Changes outside the target, locks named (Priority: P1)

The person declares the edit's target (some tracks and a tick range). Every change outside it is listed (track, note or
controller, what changed), and any change to a locked track, locked note or notes region lock is flagged as a lock
change.

**Acceptance Scenarios**:

1. **Given** target = Lead, bars 2-3, and an edit that also changes a Bass note in bar 2, **Then** one non-target change
   is listed for Bass.
2. **Given** an edit that changes a locked note inside the target, **Then** it is listed as a lock change.
3. **Given** an edit that changes only target notes, **Then** the list is empty and the review says "no change outside
   the target".

### User Story 3 - Ensemble side effect (Priority: P2)

When an edit makes a note double a note of another track (same onset, pitch equal or a whole number of octaves apart), and that doubling was not there before, the review names it: both tracks, the bar and beat, the pitches.

**Acceptance Scenarios**:

1. **Given** an edit that moves a Lead note onto the pitch an octave above a Pad note at the same onset, **Then** one new
   doubling Lead/Pad is named.
2. **Given** a doubling that already existed before the edit, **Then** it is not named.

### User Story 4 - Reject keeps the selection (Priority: P2)

A keyboard user selects tracks, notes and a bar range, reviews a proposal in the composer workbench and rejects it with
the keyboard. Their shared selection is the same afterwards, and the keyboard focus stays in the workbench.

**Acceptance Scenarios**:

1. **Given** a shared selection of one track, two notes and bars 1-2, **When** the person presses Space on the focused
   Reject control, **Then** the proposal is gone and the selection (tracks, active track, notes, range) is unchanged.

### User Story 5 - Same-settings audition (Priority: P3, existing)

The before and after are auditioned with the same instrument, gain and position. MG-500 already does this; its test
`core.ab_audition` is the proof, and nothing is built for it.

### Edge Cases

- Notes are matched by their stable id; a note whose id is new is added, a missing id removed.
- A track only in the after version: all its notes count as added and it is a non-target change unless in the target.
- Controller events have no ids: they are compared as sorted lists per track; the counts are the multiset difference
  (an event present in both with a different value at the same tick and type and number counts as changed).
- An empty target (no tracks) means every change is outside it.
- A doubling is the same onset tick and pitches equal or 12, 24, ... apart; drum tracks are not checked for doubling.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Per track, count notes added, removed, changed and unchanged, and per field the changed notes for onset,
  length, pitch, velocity, articulation and lock. A note changed in two fields counts once as changed and once in each
  of the two fields.
- **FR-002**: Per track, count controller events added, removed and changed, as in Edge Cases.
- **FR-003**: Given a target (track set, tick range [start, end)), list every note or controller change that is not on a
  target track starting in the range on its before or its after side; a controller is inside when it is on a target
  track at a tick in the range.
- **FR-004**: Flag as a lock change every change to a note or controller of a track locked on the before side, a note
  locked on the before side, or a note or controller under a notes region lock of the before side (region locks with
  the notes kind that cover the track and overlap the note's sounding span or the controller's tick).
- **FR-005**: Name each new doubling: a note of track X changed or added by the edit that starts at the same tick as a
  note of track Y (X ≠ Y, neither a drum track), pitches equal or a multiple of 12 apart, where that pair (by note
  ids) was not a doubling before.
- **FR-006**: An oracle recomputes the counts independently and refuses a review whose counts differ; the velocity-swap
  case refuses a summary-only reviewer.
- **FR-007**: Rejecting a workbench proposal by keyboard leaves the shared selection unchanged and the focus in the
  workbench.
- **FR-008**: Read-only: computing the review never changes either song; deterministic; no model or provider.

### Key Entities

- **Edit impact**: per-track counts, non-target change list, lock changes, new doublings.
- **Target**: track ids and a tick range.

## Success Criteria *(mandatory)*

- **SC-001**: On the planted cases, every count matches the hand-worked value (velocity swap: 2 velocity changes).
- **SC-002**: Three planted faults are refused: a summary-only reviewer, a missed non-target change, a missed doubling.
- **SC-003**: The keyboard reject leaves the selection identical (tracks, active, notes, range).
- **SC-004**: AC-1 is shown by the existing `core.ab_audition` passing.

## Assumptions

- The review is a library function with tests; a panel that shows it is a follow-up (the MG-498 diff panel already
  shows note changes).
- Doubling is judged by pitch and onset only; whether it sounds good is not judged.
