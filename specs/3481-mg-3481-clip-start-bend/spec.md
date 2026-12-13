# Feature Specification: Section clips start with the bend in force

**Feature Branch**: `feat/b1000-midi-export`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-3481: A section clip that starts after a pitch bend and a program change carries both at its start. Today the clip starts with the bend at the
centre. Other controllers in force are written or listed in the report.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Are other controllers written now? → A: No, listed as today. Writing them would change the bytes of existing clips, and the text allows the list.
- Q: Does the report get a new format number? → A: No. The new entry appears only when there is something to list, so other reports keep their bytes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A clip sounds like the song (Priority: P1)

A musician drops the chorus clip into an empty project. A bend that began in the verse is still held there, so the clip starts bent, as the song does.

**Why this priority**: otherwise the first notes of the clip are out of tune.

**Independent Test**: export a clip that starts after a bend of +200 and a program change; read it with the independent MIDI reader.

**Acceptance Scenarios**:

1. **Given** a track with a program change and a bend to +200 before bar 5, **When** bars 5 to 8 are exported as a clip, **Then** the clip has the
   program and the bend +200 at its first tick, before the first note.
2. **Given** controller 11 was set before the clip, **When** the clip is exported, **Then** the report lists it with its value.
3. **Given** a bend that returned to the centre before the clip, **When** the clip is exported, **Then** the clip has the same bytes as before this
   feature.

### Edge Cases

- A bend event stands exactly on the first tick of the clip: only that one is written.
- Channel pressure is held across the start: it is treated like the bend.
- Pressure of single keys is not carried: it belongs to notes that began earlier and are left out.
- The bend range set by controllers before the clip is listed with the other controllers, not written.
- A bend that is not centred at the end of the clip is not part of this feature (MG-2112).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A clip MUST carry, at its first tick and before its first note, the pitch bend in force when that is not the centre.
- **FR-002**: The same MUST hold for a channel pressure in force that is not 0.
- **FR-003**: The program in force MUST still be written at the first tick.
- **FR-004**: Each value written for this reason MUST be listed in the clip's entry of `stems.json`.
- **FR-005**: Other controllers in force MUST be listed as before.
- **FR-006**: The song file, the stems and every clip without such a state MUST stay as they are, byte for byte.
- **FR-007**: The song itself MUST NOT change, and nothing MUST be sent anywhere.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the example, the bend read at the first tick is +200 and not 0.
- **SC-002**: 100% of the clips that start at the centre without pressure keep their bytes.

## Assumptions

- A held state alone does not make a clip: a track without any event inside the region still has no clip file.
