# Feature Specification: Pressure and MPE in an MGL plan

**Feature Branch**: `feat/language-lane-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1393 (CAP-0103). Channel pressure, poly pressure and MPE are expressible in a plan and
measured."

Words: *channel pressure* is how hard the keys of a whole channel are held; *poly pressure* is the same for one key;
*MPE* (MIDI Polyphonic Expression) gives each sounding note its own channel, so that each can bend and swell alone.

## Clarifications

### Session 2026-12-12

Resolved with reversible defaults under the standing autonomy rule, no owner question.

- Q: One statement or two for the two kinds of pressure? → A: One, `PRESSURE [key] value AT place`; with a key it is poly
  pressure, without one channel pressure.
- Q: Is `PRESSURE` a reserved word? → A: No; names that are already in use stay allowed, and the language revision grows
  only by an addition.
- Q: Does MPE need its own statement? → A: No. A zone is announced with the three controller events the MIDI
  specification defines, and each voice is a track on its own channel; only pressure was missing.
- Q: Where is it measured? → A: In `midigenesis analyze`, in one extra block that appears only when the song has such
  events.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Write pressure in a plan (Priority: P1)

A musician writes pressure for a track, or for one key of a chord, next to the notes it belongs to.

**Independent Test**: compile a plan with both kinds and read the events of the MIDI file.

**Acceptance Scenarios**:

1. **Given** `PRESSURE 80 AT BAR 2` in a patch of a track, **When** the plan is compiled, **Then** the MIDI file has one
   channel pressure message of value 80 on that track's channel at that place, and no controller 1 message.
2. **Given** `PRESSURE E4 60 AT BAR 2 BEAT 3`, **When** it is compiled, **Then** the file has one poly pressure message
   for key E4 with value 60.
3. **Given** a value outside 0 to 127, **When** the plan is checked, **Then** it is refused with the range code.

### User Story 2 - Write an MPE part (Priority: P1)

**Independent Test**: compile the documented MPE plan and read the file's channels.

**Acceptance Scenarios**:

1. **Given** a plan with a zone track that announces the MPE zone and one track per voice on its own channel with bend,
   timbre (controller 74) and pressure, **When** it is compiled, **Then** the file announces the zone before the first
   note and each voice's expression is only on that voice's channel.

### User Story 3 - See what a song uses (Priority: P2)

**Independent Test**: analyze a song with pressure, one with an MPE zone and one with neither.

**Acceptance Scenarios**:

1. **Given** a song with such events, **When** it is analyzed, **Then** the report counts channel pressure and poly
   pressure events and lists each MPE zone with its channels and its bend, timbre and pressure events.
2. **Given** a song without them, **When** it is analyzed, **Then** the report is the same as before.

### Edge Cases

- A second pressure event for the same channel or key at the same place replaces the first, as controllers do.
- A track, theme or section named `PRESSURE` in an existing plan keeps working.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A plan MUST be able to state channel pressure and poly pressure as exact events inside a patch, in the text
  form and in the JSON form, with a value from 0 to 127.
- **FR-002**: The events MUST reach the song and the MIDI file as pressure messages, never as a controller.
- **FR-003**: Formatting a plan and reading it again MUST keep every pressure event.
- **FR-004**: An MPE part MUST be writable with plan statements alone; the MGL guide shows one complete example.
- **FR-005**: The analysis MUST count channel pressure and poly pressure events and describe each MPE zone; a song without
  them gets an unchanged report.
- **FR-006**: Every plan that was valid before MUST stay valid with the same meaning and the same MIDI file.

### Key Entities

- **Pressure event**: place, value 0 to 127, and for poly pressure the key.
- **MPE zone**: one zone channel and the number of voice channels next to it.

## Success Criteria *(mandatory)*

- **SC-001**: In the test song, 100% of the stated pressure events are found in the MIDI file with channel, key, value and
  place, and 0 controller 1 messages.
- **SC-002**: For the MPE example the analysis names 1 zone with the stated number of voices and event counts.
- **SC-003**: All MIDI file hashes recorded for existing plans are unchanged.

## Assumptions

- The MPE zone is the lower one (zone channel 1, voices on channels 2 and up) or the upper one (zone channel 16, voices
  downwards), as in the published MIDI specification.
- Turning an ordinary polyphonic track into MPE voices automatically is not part of this feature.
- Turning a MIDI file back into a plan keeps its present report: pressure is dropped there with a warning. Carrying it
  over changes a pinned report and needs its own decision.
