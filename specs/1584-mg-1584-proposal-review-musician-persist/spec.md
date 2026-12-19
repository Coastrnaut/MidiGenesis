# Feature Specification: A selected bar range reaches the change request as the same musical range (MG-1584)

**Feature Branch**: `feat/w1-g029-proposal-review`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger row MG-1584 (CAP-0211, proposal review, actor musician). AC-1: a bar range selected in the roll is
carried into a change request and confirmed as the same musical range, also when the range crosses a meter change
(fail: the request uses a tick range that shifts after the meter change).

## Clarifications

### Session 2026-12-18

- Q: Which change request carries the range? → A: The contextual AI action (MG-594: regenerate, vary, revise from the
  roll or timeline), whose stored MG-453 region instruction holds the bars; the confirmation is its preview text.
- Q: What does "confirmed as the same musical range" show? → A: One line naming the bars (1-based, inclusive), the meter
  of each part of the range (for example "bar 4 in 4/4, bars 5-6 in 3/4") and the start and end as bar and beat; the
  range's span in ticks equals the selection's span (lead default, reversible).
- Q: What if the selection does not start or end on a bar line? → A: The request uses whole bars (as today); the line
  says the selection was widened to whole bars.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The selected bars are the bars the request acts on (Priority: P1)

A musician selects bars 4-6 in the roll of a song that changes from 4/4 to 3/4 at bar 5 and asks for a regeneration.
The preview confirms "bars 4-6", shows that bar 4 is in 4/4 and bars 5-6 in 3/4, and the stored request covers exactly
those bars.

**Why this priority**: a range carried as ticks or counted with the first meter would cover different music after the
meter change.

**Independent Test**: a song 4/4 bars 1-4 then 3/4 from bar 5; the selection of bars 4-6 becomes an editor context, the
resolved target covers bars 4-6, the target's tick span equals the selection's tick span, and the confirmation line
names the bars and both meters.

**Acceptance Scenarios**:

1. **Given** a selection of bars 4-6 across a 4/4 to 3/4 change, **When** it is carried into a contextual action,
   **Then** the target is bars 4-6 and its start and end ticks equal the selection's.
2. **Given** the same request, **When** the preview is shown, **Then** it holds the line "Range: bars 4-6 (bar 4 in 4/4,
   bars 5-6 in 3/4), from bar 4 beat 1 to the end of bar 6".
3. **Given** a selection inside one meter, **When** it is carried, **Then** the line names one meter.
4. **Given** a selection starting or ending inside a bar, **When** it is carried, **Then** the line ends with "; the
   selection was widened to whole bars".

### Edge Cases

- No range selected (notes only): the bars come from the notes, as today; the line is still shown.
- The selection runs past the last bar: the bars are those the selection reports, unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The editor context MUST be built from the shared selection by one Qt-free function used by every editor
  surface (layered roll, timelines).
- **FR-002**: The carried bar range MUST be the selection's whole bars (1-based inclusive), and the target's tick span
  (time map, meter-aware) MUST equal the selection's whole-bar span.
- **FR-003**: The preview MUST show the range line of the clarification (bars, meter of each part, start and end bar and
  beat), and, when the selection was widened to whole bars, end with "; the selection was widened to whole bars".
- **FR-004**: Nothing else in the request or preview changes.

## Success Criteria *(mandatory)*

- **SC-001**: For the fixture, the target's tick span equals the selection's (2 of 2 ticks equal) and covers bars 4-6.
- **SC-002**: The confirmation line names both meters with their bars (2 of 2 parts).
- **SC-003**: A single-meter selection's line names 1 meter; a mid-bar selection's line says "widened".

## Assumptions

- The MG-453 region instruction already resolves bars through the meter-aware time map; this feature makes the
  selection-to-request step shared, checked and confirmed.
