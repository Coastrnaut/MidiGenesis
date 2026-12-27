# Feature Specification: MG-4140 Key pressure follows the note map in the lane export

**Feature Branch**: `fix/midi-faults` (spec folder `specs/4140-mg-4140-lane-export-pressure-follows-map`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-4140 (re-check of passed features, rows 79-85, 2026-12-22). When a lane's note map moves a note, its key pressure stays on the old key, so the exported file presses a key that does not sound. AC-1: with 36=24 the pressure of key 36 is written on 24 [planted: today's order]. AC-2: a map, a range and a key switch together are exported by the command and by MCP, and the .mid is read back. AC-3: without a map the bytes are as today.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Does the lane report gain a count of moved pressure events? → A: No; the report and its JSON stay as they are (the pressure simply follows its note), so the MCP output schema does not change.
- Q: What happens to pressure when two keys of one part are mapped to one key? → A: Both keep their events, on the new key, in time order; none is dropped or merged.
- Q: How is "the bytes are as today" shown without a map? → A: Three ways: the change acts only when the lane has a map; the existing lane export tests (which compare tracks and file contents) pass unchanged; and the export of a song with key pressure to a layout without a map is compared byte for byte with the same export made by the build of the base commit fb5dd0b012 (the batch P gate's binary, copied out of the gate folder before it is run); that SHA-256 is recorded in the command test.
- Q: Does a drum lane split from one part change which pressure it carries? → A: No; only the key of each event changes under a map; which lanes receive a part's controls stays as today.
- Q: Do key-switch notes get pressure? → A: No; key switches add notes only, as today.

## Background

A DAW lane layout can give a lane a note map (for example 36=24: the kick written on key 36 is played on key 24 of the instrument). The lane export moves the notes, but copies each part's key pressure (polyphonic aftertouch) as it is, still naming the old key. The exported file then holds pressure on a key that has no note, and the note that sounds gets none. The re-check confirmed this on the code: notes are moved in the note-map step, while the part's controls are copied unchanged when the lane's track is assembled.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Pressure lands on the key that sounds (Priority: P1)

A person exports a song to a layout whose kick lane maps key 36 to 24. The kick part holds key pressure on key 36. In the exported file the pressure is on key 24, where the kick now sounds.

**Why this priority**: it is the fault.

**Independent Test**: one part with notes and key pressure on key 36, a layout with 36=24.

**Acceptance Scenarios**:

1. **Given** a kick part with a note on key 36 and three key-pressure events on key 36, and a lane map 36=24, **When** the song is exported to lanes, **Then** the lane's track has the note on 24 and the three pressure events on key 24, with the same times and values, and none on key 36.
2. **Given** the same part with pressure on key 38 (not in the map), **When** exported, **Then** that pressure stays on 38.
3. **Given** a map entry limited to parts whose name holds a word (for example 24=12 for "mute"), **When** a part without that word has pressure on 24, **Then** its pressure stays on 24, just as its notes do.
4. **Given** the planted wrong export (pressure left on 36), **When** the test's check reads it, **Then** the check rejects it.

---

### User Story 2 - The whole export path, read back (Priority: P1)

A person exports with a layout that has a note map, a range and a key switch at once, once with the `midigenesis lanes export` command and once with the MCP tool `export.lanes`, and the written file, read back by the independent file reader, has its pressure on the mapped key, the key-switch notes and the range report.

**Why this priority**: the ask names both ways in.

**Independent Test**: the command test and the MCP test on one small song.

**Acceptance Scenarios**:

1. **Given** a song with a kick part (notes and key pressure on 36) and a guitar part, and a layout with 36=24 on the kick lane and a range and a key switch on the guitar lane, **When** exported with the command, **Then** the file read back has the pressure on key 24 and none on 36, the key-switch note is present and the report counts the notes out of range.
2. **Given** the same song and layout, **When** exported with `export.lanes`, **Then** the returned file has the same pressure events on key 24.

---

### User Story 3 - Nothing else changes (Priority: P1)

A song exported to a layout without a note map gives the same bytes as today, also when it has key pressure.

**Why this priority**: an export that changes without a map would change every song that never asked for pressure.

**Independent Test**: export the pressure song without a map and compare its checksum with the base build's.

**Acceptance Scenarios**:

1. **Given** a song with key pressure and a layout without a note map, **When** exported, **Then** the lane tracks equal those of today's export event for event.

### Edge Cases

- Two keys of one part mapped to one key: pressure of both lands on the new key, in time order; nothing is dropped.
- Channel pressure, pitch bend and controllers have no key and are not moved.
- A lane with parts of which only some have pressure: each part's pressure follows that part's own map entries; which part decides the lane's key-pressure course is unchanged.
- The song itself is not changed; only the exported tracks are.
- Covers every song kind the lane export reads (projects, MGL and MIDI files opened as songs).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a lane has a note map, the lane export MUST write each key-pressure event of a part on the key the map gives that part's notes of the same key (the same entry choice as for notes: an entry with a word of the part's name first, then a general one), with time and value unchanged.
- **FR-002**: Key pressure on a key that has no map entry for that part MUST stay on its key.
- **FR-003**: Without a note map, the exported tracks and file bytes MUST be the same as before this change; the command test compares the SHA-256 of such an export of a song with key pressure to the one recorded from the base build.
- **FR-004**: The command `midigenesis lanes export` and the MCP tool `export.lanes` MUST both give the moved pressure, since they share the export.
- **FR-005**: The feature's test MUST reject a planted wrong export in which the pressure of key 36 is left on 36 under the map 36=24.

### Key Entities

- **Key-pressure event**: time, key, value, on one part.
- **Note map entry**: from key, to key, optional word of the part's name.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted songs of User Stories 1 and 2, every pressure event of a mapped key is on its new key and none on the old: 100%.
- **SC-002**: The planted wrong export of FR-005 is rejected.
- **SC-003**: All existing lane export tests pass unchanged, and an export without a map equals today's event for event.

## Assumptions

- The note map is the only lane setting that moves keys; range and key switch do not move notes, so they do not move pressure.
- No MGL, layout file format or metric changes.
