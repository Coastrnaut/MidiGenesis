# Feature Specification: the resume choice counts what will really continue

**Feature**: MG-4951
**Created**: 2026-12-25
**Status**: Draft
**Input**: "N item(s) will continue" doesn't count uncertain items, which are never sent again.

## The fault

Before a stopped run goes on, the studio shows a choice with one picture per unfinished item and the line "3 item(s) will
continue from the saved records." The number includes uncertain items. An uncertain item is one whose answer may have been
lost: it is never sent again without the person's decision, so it doesn't continue. It also includes items that wait for the
person's approval. The pictures' legend says both, so the line contradicts the legend below it. Found by the outside reader
of MG-3940 (CLOSE4/report.md, 2026-12-25).

## Clarifications

### Session 2026-12-25

- Q: What does the line say? → A: Documented default, waiting for the owner because it is a new sentence: "3 item(s) are not
  finished. To continue from the saved records: 1. Waiting for your approval: 1. Uncertain, never sent again without your
  decision: 1." The first sentence is the reader's proposal; the numbers after it answer how many continue.
- Q: Are parts with the number 0 shown? → A: "To continue" always, so that "0" is said. The other two only when there are any.
- Q: Which items count as continuing? → A: Those not started (queued or ready) and those interrupted: the same marks as in the
  legend. The line counts states; it doesn't predict the order or whether an earlier item holds a later one back.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The number is true (Priority: P1)

A person reopens a song whose run stopped while a request was out, and presses Resume.

**Why this priority**: the person decides from this line; a request that may have cost money is not repeated, and the line said
that it goes on.

**Independent Test**: open the choice with items in each state and read the line.

**Acceptance Scenarios**:

1. **Given** one interrupted, one waiting and one uncertain item, **When** the choice opens, **Then** the line is the sentence in
   Clarifications, with 3, 1, 1 and 1. (Planted: uncertain items are counted among those that continue.)
2. **Given** two items that are queued or interrupted, **When** it opens, **Then** the line is "2 item(s) are not finished. To
   continue from the saved records: 2."
3. **Given** only one uncertain item, **When** it opens, **Then** the line says 1 not finished, 0 to continue and 1 uncertain.
4. **Given** a saved session with an uncertain item, **When** the person presses Resume in the run controls, **Then** the line
   of the choice gives the numbers of the saved states, and after Resume no uncertain item was sent again.

### Edge Cases

- No unfinished item: no choice opens, as before (MG-3940).
- 50 items: the line stays one line of numbers and wraps in a narrow window.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The line MUST give the number of all items shown, and the number of those that continue: not started or interrupted.
- **FR-002**: An uncertain item MUST NOT be counted among those that continue; when there are any, the line MUST give their number
  and say that they are never sent again without the person's decision.
- **FR-003**: An item that waits for approval MUST NOT be counted among those that continue; when there are any, the line MUST give
  their number.
- **FR-004**: The numbers of the parts MUST add up to the number of items.
- **FR-005**: What Resume does MUST NOT change: nothing is sent by the choice, and an uncertain item stays uncertain (MG-3940 FR-007).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the 5 states an unfinished item can have, 0 uncertain and 0 waiting items are counted as continuing (today: all).
- **SC-002**: The parts add up in 4 of 4 mixtures (mixed, only continuing, only uncertain, only waiting).

## Assumptions

- Extends MG-3940, whose contract (specs/3940-mg-3940-studio-resume-thumbnail/contracts/resume-choice.md) held the old line.
- Out of scope: the marks, the legend, the buttons and what Resume does.
