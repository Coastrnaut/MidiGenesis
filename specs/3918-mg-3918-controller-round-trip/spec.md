# Feature Specification: Controller curves survive the MIDI file (MG-3918)

**Feature Branch**: `feat/r7-g093-export`

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-3918 (split part c of MG-2118, CAP-0501 AC-3 and AC-4). Writing a song to MIDI and reading it back
keeps every controller event (tick, type, number, value, order at one tick) and the note order; an imported dense CC curve is
written back unchanged, and a one-span edit changes only points inside the span. Tests first; product code only where a test finds
a gap."

**Parent**: part c of MG-2118. The parent spec, plan and clarifications are in
`specs/2118-mg-2118-exported-midi-or-package-system-persist-part-1-of-2/`: User Story 3, FR-003, FR-004, SC-003, SC-004 and plan
section "c. Controller round trip". The parts already written there are carried over here, and the parent folder is left
unchanged.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: Which MIDI file version do the round-trip checks use? → A: the current default (V3), which every export path writes. V1
  and V2 are not changed and are checked only in that their bytes for other inputs stay the same.
- Q: What does "the order of events at one tick" mean when the events are of different kinds? → A: the song's stored
  (canonical) order: at one tick, events sorted by kind (program change, control change, pitch bend, channel pressure, key
  pressure), and events of one kind in the order they were added. This is the order the piano roll keeps, and the order the
  comparison uses.
- Q: How dense is the imported curve in the test? → A: one controller 1 point every 10 ticks over four bars (at least 100 points),
  with two points at one tick, written as a MIDI file by the test itself; no committed file is added.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Swells, sustain and note order come back from the file (Priority: P1)

A person who exports a song to MIDI and opens the file again (in MidiGenesis or a DAW) gets the same expression curve
breakpoints, the same sustain presses and the same order of notes that start together, so the swell can still be edited point by
point.

**Why this priority**: it is CAP-0501 AC-3. A curve that comes back thinned, moved or reordered can no longer be edited the way it
was drawn.

**Independent Test**: build a track with an expression swell, sustain presses and a chord whose notes start together; write it to
a MIDI file, read it back, and compare every controller event and the note order.

**Acceptance Scenarios**:

1. **Given** a track with an expression (controller 11) swell of at least 8 points, sustain (controller 64) pressed and released
   twice and a pitch bend, **When** the song is written to MIDI and read back, **Then** every controller event has the same tick,
   type, number and value, in the same order, as before.
2. **Given** two controller events at one tick (a sustain release and a new press at the same tick), **When** written and read
   back, **Then** both come back in their original order.
3. **Given** three notes that start together (a chord) and a note that starts at the same tick as a controller event, **When**
   written and read back, **Then** the notes come back in the same order (by start, then pitch) with the same lengths.

---

### User Story 2 - An imported curve is written back exactly (Priority: P1)

A person who imports a MIDI file with a dense controller curve, edits one part of it and exports it again gets every point
outside the edited part written back unchanged.

**Why this priority**: it is CAP-0501 AC-4. An export that resamples or thins a curve nobody touched changes the performance.

**Independent Test**: a MIDI file with a modulation (controller 1) curve of one point every 10 ticks, two of them at one tick;
import, export, compare; then edit one span and compare the points outside it.

**Acceptance Scenarios**:

1. **Given** an imported file with a dense controller 1 curve, **When** it is exported without edits, **Then** every point (tick,
   number, value, order) is written unchanged.
2. **Given** the same curve with one span redrawn, **When** exported, **Then** every point before and after the span is unchanged
   and the points inside it are the redrawn ones.

### Edge Cases

- Two points of one curve at the same tick: both kept, in their order.
- A controller event at the same tick as a note-on: the controller still comes first in the file, as today, so it applies to that
  note.
- A curve point at tick 0: kept at tick 0.
- The written file version (V1, V2, V3) changes nothing for these cases. For other inputs the version behaviour stays as it is.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Writing a song to MIDI (version V3) and reading it back MUST keep every controller event of each track: tick, type,
  number (controller, program or key), value and the order of events at one tick (the stored order: by kind, then as added).
  Events the export adds from the track's own settings (its initial program, volume and pan at tick 0) are not song events: the
  comparison leaves out only those, and names each one.
- **FR-002**: Writing and reading back MUST keep the note order of each track (by start, then pitch) and each note's start,
  length, pitch and velocity.
- **FR-003**: An imported controller curve exported without edits MUST be written back with every point unchanged, including two
  points at one tick.
- **FR-004**: After an edit of one span of a curve, every point outside the span MUST be written back unchanged.
- **FR-005**: The checks MUST be proved by tests that fail on two planted faults: a curve thinned to every other point
  (`resampled-curve`) and two events at one tick swapped (`order-swapped`).
- **FR-006**: Product code changes only where a test finds a gap. Any fix MUST keep the written bytes of songs that already round
  trip, and the MIDI file version behaviour for other inputs.

### Key Entities

- **Controller event**: tick, type (control change, program change, pitch bend, channel pressure, key pressure), number, value,
  and its place among the events of the same tick.
- **Curve span**: the part of one controller lane that an edit redraws, from its first point to just after its last point.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a round trip, 100% of controller events (tick, type, number, value, order) and 100% of notes (order, start,
  length, pitch, velocity) are equal.
- **SC-002**: An imported dense curve (at least 100 points, two at one tick) exported without edits has 100% of its points equal.
- **SC-003**: After a one-span edit, 100% of the points outside the span are equal.
- **SC-004**: Each planted fault (`resampled-curve`, `order-swapped`) makes the comparison fail.

## Assumptions

- The swell has the shape of the MG-2171 expression swell (a rise and a fall drawn as points on controller 11).
- The edit is made with the piano roll's expression edit (redraw one span of a lane), the same edit the studio uses.
- Today's writer already orders controllers before note-ons at one tick. This part adds the tests that prove it and changes code
  only if a test fails.
- MG-3917 (score marks) and MG-3919 (bridge tempo) are separate parts of MG-2118 and are not in this scope.
