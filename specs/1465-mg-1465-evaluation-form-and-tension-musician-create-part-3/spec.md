# Feature Specification: controller curves per section

**Feature**: MG-1465 | **Created**: 2026-12-13 | **Status**: Draft
**Source**: CAP-0151 (form and tension) AC-3

## Background

Risers and filter sweeps are made with MIDI controllers (CC) that move over a section. A song plan can only write single controller events at
exact beats (PATCH), so a smooth sweep needs a line for each step.

## Clarifications

### Session 2026-12-13

The lead decided in advance that the documented default is taken where it can be changed later.

- Q: Where is a curve stated? → A: in the block that a track already has for one section, with controller number, start and end value.
- Q: How fine is a curve? → A: one event for each value that changes, at most eight per quarter note.
- Q: Is the controller reset after the section? → A: no; the plan sets it again where it wants to.
- Q: A single exact event (PATCH) at the same beat and controller: which counts? → A: the exact event; it replaces the one of the curve.
- Q: The next section starts with the value the last one ended with: is the first event left out? → A: no; each section with a curve starts with
  its own event, so that a part of the song played alone is right.

## User Scenarios & Testing

### User Story 1 - A sweep in one line (Priority: P1)

**Why this priority**: this is the whole request.

**Independent Test**: a pad track with controller 74 from 20 to 110 in one section; read the controller events of the MIDI file.

**Acceptance Scenarios**:

1. **Given** a pad with controller 74 from 20 to 110 in section BUILD, **When** the song is exported, **Then** the file has events of controller 74 on
   the pad's channel that start with 20 at the first beat of BUILD, only rise, and reach 110 before BUILD ends.
2. **Given** two sections with different curves, **When** the song is exported, **Then** each section has its own events.
3. **Given** one value without an end, **When** the song is exported, **Then** there is one event at the start of the section.

### Edge Cases

- Two tracks on one channel with the same controller: both curves are written and the instrument follows the latest event, as for exact events.
- A locked track: it stays as it is, without the curve.
- A section too short for two events: it has one event, with the end value, at its start.
- After the section the controller stays at its last value until the plan sets it again; nothing is reset without being asked.
- The track is muted in the section: its curve is still written, because a controller can shape notes that still sound.
- The same controller twice in one section: the plan is refused.
- A controller number or value outside 0 to 127: the plan is refused. Controllers 120 to 127 are refused too; they are commands, such as "all
  notes off".

## Requirements

### Functional Requirements

- **FR-001**: A track of a plan MUST be able to name, for a section, controllers with a start and an optional end value.
- **FR-002**: The MIDI export MUST have the matching events on the track's channel, the first at the start of the section with the start value and
  the last inside the section with the end value, along a straight line.
- **FR-003**: Inside one curve two events in a row MUST NOT have the same value.
- **FR-004**: A section that is played more than once under the same name MUST have the curve each time.
- **FR-005**: Controller events that the person wrote exactly (PATCH) MUST stay; a PATCH that clears controls also clears the curve in its bars.
- **FR-006**: Plans without curves MUST give the same file as before. Notes MUST NOT change by a curve.
- **FR-007**: The text form and the JSON form of a plan MUST both carry the curves and keep them.

## Success Criteria

- **SC-001**: In the test plan every section with a curve has its first event at its first tick and its end value before its last tick.
- **SC-002**: All fixed hashes of older plans stay.

## Assumptions

- A curve belongs to a track in a section, not to the whole section, because a sweep is meant for one instrument.
- The sound of a controller depends on the instrument that plays the file.
