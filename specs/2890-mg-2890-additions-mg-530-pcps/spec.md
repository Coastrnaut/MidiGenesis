# Feature Specification: An old screen-reader item never names another note

**Feature Branch**: `feat/b1000-studio-edit-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-2890 (ledger AC-1): "Old child must never announce new note's ID/name; list-size assertions do not test stale
handle identity.; stale child check after a large zoom change". Addition to MG-530. Test only.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: When is a name "the same", although words such as "selected" may change? → A: When pitch, position, length and track are the same; state words may change.
- Q: May a remembered item of a note in view be gone? → A: No; it must still answer for that note.
- Q: Is a new item needed when a note comes back? → A: Either the old identity or a new one is fine; the name must be the note's own.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A screen reader never reads the wrong note (Priority: P1)

A person uses the layered piano roll with a screen reader. The screen reader remembers the item of a note. The person zooms far
in or scrolls away, so that other notes are in view. The remembered item either still stands for the same note or is gone; it
never reads another note.

**Why this priority**: a wrong name is worse than silence: the person would change the wrong note.

**Independent Test**: remember every item and its name, change the view, look up each remembered item again.

**Acceptance Scenarios**:

1. **Given** all notes are in view and each item is remembered, **When** the view is zoomed far in, so that only some notes are
   left, **Then** each remembered item of a note out of view is gone, and each of a note still in view names that same note.
2. **Given** that zoomed view, **When** the person zooms back out, **Then** every note has an item with its own name, and no
   remembered item that was gone names any note.
3. **Given** all notes are in view, **When** the person scrolls in time or in pitch and back, **Then** the same holds.
4. **Given** the note cursor is on a note, **When** the view is zoomed far in somewhere else, **Then** the item of the cursor
   note, if there is one, still names the cursor note.

### Edge Cases

- A view that shows no note at all: no remembered item of a note without the cursor is left.
- The number of items may be the same before and after although they are other notes: the check compares identity, not counts.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A test MUST remember the identity and the name of each item, change the view by a large zoom, by scrolling in time
  and by scrolling in pitch, and MUST look up every remembered identity after each change.
- **FR-002**: For each remembered identity the test MUST accept only two results: nothing, or the same note
  (pitch, position, length and track; state words such as "selected" may change). Nothing is accepted only for a note that is
  out of view.
- **FR-003**: The test MUST go back to the first view and check that every item names its own note.
- **FR-004**: The test MUST include the note with the cursor.
- **FR-005**: The program itself MUST NOT change, unless the test shows a fault when it is run.

### Key Entities

- **Item**: what a screen reader sees for one note.
- **Remembered item**: the identity of an item, kept by the reader after the view has changed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 kinds of change are covered: zoom, time scroll, pitch scroll; in each at least one note leaves and, for the zoom,
  at least one stays.
- **SC-002**: Remembered items that name another note: 0.

## Assumptions

- "Large" is at least 8 times the zoom of the first view.
- A remembered item that was removed is not used again for another note within the test.

## Dependencies

MG-530 (screen-reader items of the piano roll).
