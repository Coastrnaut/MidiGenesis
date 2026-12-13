# Feature Specification: Resize a note with clicks only

**Feature Branch**: `feat/b1000-studio-edit-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-2495 (ledger AC-1): "resize note click only @ piano-roll-screen". AC-2: "Compare stable note IDs and history
length, not just final displayed pitch."

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Does a click change both edges? → A: No, four separate buttons: one edge and one direction each.
- Q: How far does one click go? → A: One grid step, or one beat without snapping, as the keyboard resize does.
- Q: Do the buttons also act on the single-track roll? → A: No; they are hidden while it is in front.
- Q: Where does the reason for a refusal appear? → A: In the status line of the layered roll, where refused drags already appear.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Change a note's length without dragging (Priority: P1)

A musician who cannot hold and drag a pointer clicks a note in the layered piano roll, then clicks "End" with the right
arrow. The note ends one grid step later, exactly as if its edge had been dragged there with snapping.

**Why this priority**: today the length changes only by dragging an edge of a few pixels or with a three-key shortcut.

**Independent Test**: click a note, click each of the four buttons once, compare start and length with a snapped drag.

**Acceptance Scenarios**:

1. **Given** one selected note and snapping on, **When** the person clicks "End later", **Then** the note ends at the next grid
   line and its start is unchanged; "End earlier", "Start later" and "Start earlier" do the same for their edge and direction.
2. **Given** the same song twice, **When** one note is resized with a click and the other by dragging the edge to the same grid
   line, **Then** both notes have the same start, length, pitch and number, and both histories have one more step.
3. **Given** a click has resized a note, **When** the person chooses Undo once, **Then** the song is as before the click.
4. **Given** nothing is selected, **When** the person looks at the buttons, **Then** they cannot be used.
5. **Given** a locked note, **When** the person clicks it, **Then** it is not selected, the reason is shown and the buttons stay
   unavailable, as today for a drag.
6. **Given** a selected note that was locked afterwards, **When** the person clicks a button, **Then** nothing changes and the
   reason is shown.

### User Story 2 - A cancelled drag leaves nothing behind (Priority: P2)

**Why this priority**: a check of the pitch alone would miss a note that was replaced by a copy, or an empty history step.

**Independent Test**: cancel a drag in each of the three ways; compare the note numbers and the number of history steps.

**Acceptance Scenarios**:

1. **Given** a drag in progress, **When** it ends by Escape, by loss of focus or by a change of tool, **Then** the song has the
   same note numbers and the same number of history steps as before.

### Edge Cases

- A note at the very start of the song: "Start earlier" changes nothing and adds no history step.
- Making a note shorter than the shortest length: refused with the reason, nothing changed.
- Several notes selected: all change by the same amount, in one history step.
- Snapping off: one click is one beat, as with the keyboard.
- The other piano roll (single track) is in front: the buttons are hidden, because they do not act on it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The layered piano roll of the Edit workspace MUST have four buttons: start earlier, start later, end earlier, end
  later. Each click changes the selected notes by one grid step, or one beat without snapping.
- **FR-002**: A click MUST use the same edit, the same limits and the same lock checks as the existing keyboard resize.
- **FR-003**: Each click that changes the song MUST be exactly one history step and MUST keep the numbers of all notes.
- **FR-004**: The buttons MUST be unavailable while nothing is selected, and hidden while the single-track roll is in front.
- **FR-005**: A refused click MUST change nothing and MUST show the reason in the window.
- **FR-006**: Each button MUST have an accessible name of its own that says which edge moves and in which direction, and MUST be
  reachable with Tab.
- **FR-007**: The window MUST need no more height than before and MUST still fit 1280x720.
- **FR-008**: No shortcut or access key is added or changed.

### Key Entities

- **Edge**: the start or the end of the selected notes.
- **Grid step**: the distance to the next line of the grid shown in the roll.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A note can be resized with 2 clicks and 0 drags.
- **SC-002**: For all 4 buttons, start and length equal those of the snapped drag to the same line: 0 differences.
- **SC-003**: 1 click adds 1 history step; a refused or ineffective click adds 0.
- **SC-004**: After each of the 3 ways to cancel a drag: 0 changed note numbers, 0 added history steps.

## Assumptions

- The buttons stand in the row of the editor tabs, so the roll loses no height. This is a reversible choice of place.
- A detached piano roll window gets no buttons; its keyboard resize stays.
- Selecting by a click exists already (MG-413).

## Dependencies

MG-421 (move and resize), MG-417 (grid and snapping).
