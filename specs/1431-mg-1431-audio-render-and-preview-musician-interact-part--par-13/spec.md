# Feature Specification: See the articulation events before the export

**Feature Branch**: `feat/b1000-midi-export`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1431: Before exporting, an articulation preview lists the keyswitch notes and controllers that each track will get, equal to what the export then
writes.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: A separate command or an option? → A: An option of `midi-export`; the other options then mean the same in both.
- Q: Are controllers listed one by one? → A: Those of the articulation map, yes. Lanes and the song's own controllers are counted per track, because a drawn
  curve can have thousands.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Check the keyswitches first (Priority: P1)

A musician uses a keyswitch map for a sample library. Before writing files they ask which keys and controllers the export will add to each track.

**Why this priority**: a wrong map is heard only in the DAW, after the import.

**Independent Test**: take the preview, export with the same options, and compare the list with the events in the written files.

**Acceptance Scenarios**:

1. **Given** a song with staccato and legato notes and a keyswitch map, **When** the musician asks for the preview, **Then** every keyswitch
   note is listed with track, key, articulation, bar, start and end, and nothing is written.
2. **Given** the same options, **When** the musician then exports, **Then** the keyswitch notes and articulation controllers in the files are
   exactly the listed ones.
3. **Given** a map that uses a key the song plays, **When** the preview is asked for, **Then** it is refused with the same code as the export.

### Edge Cases

- A drum track: listed as "no articulation events (percussion)".
- A muted track with `--exclude-muted`: listed as "not exported (muted)", without events.
- No map: every track says that no articulation events are added; controllers from lanes and from the song are still counted.
- `--dir` is given together with the preview: the folder is neither read nor made.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `midi-export --preview` MUST list, per track, each keyswitch note (key, key name, articulation, bar, start, end, velocity) and each
  articulation controller event (controller, value, articulation, bar, position).
- **FR-002**: It MUST list, per track, how many events of each controller, of pitch bend and of channel pressure the track will hold in the file.
- **FR-003**: The list MUST equal what an export with the same options writes.
- **FR-004**: It MUST write nothing, and `--dir` MUST NOT be required.
- **FR-005**: It MUST be refused for the same reasons, with the same codes and exit codes, as the export.
- **FR-006**: Exports without `--preview` MUST stay as they are, byte for byte.
- **FR-007**: The song itself MUST NOT change, and nothing MUST be sent anywhere.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a song with both kinds of events, 0 events are listed but not written and 0 written but not listed.
- **SC-002**: After a preview, 0 files are new.

## Assumptions

- The list is text with one event per line, so that a person can read it and a script can compare it.
- Key names use middle C = C4, as in the import checklist.
