# Feature Specification: Empty lanes and 32-lane layouts

**Feature Branch**: `feat/mg-3580-3584-lane-identity`

**Created**: 2026-12-14

**Status**: Draft

**Input**: Lead brief group 1b, from Codex steer/codex d40c4f92a, "32 is a feature beside A": a song can carry 32 lanes, the pipeline's 26-27 named chairs plus headroom; empty lanes are kept; views iterate the actual rows; twenty role contracts and six names in a lock message are separate from track capacity. Builds on MG-3580 (lane lookup in the core lanes module).

## What exists today

Read from the code at integ/build-1000 1ca4de95a.

- A song saved as a project and reopened keeps every track, also one without notes.
- MIDI export writes every track, also an empty one: its name, its instrument (except an empty drum lane with instrument 0) and its end.
- MIDI import drops every file track that has no notes and no controllers, even when it is named. So an exported song with empty lanes comes back with fewer lanes, and the lane order of the pipeline's charts is lost.
- No limit of 16 or 20 tracks exists in the song itself; the mixer and the track manager list the song's actual tracks; the 20 role contracts describe assistant roles, not tracks; a lock refusal names up to eight locks and then says "and N more", but still refuses.
- There is no single way to declare a song's lane table (names, roles, instruments) before notes exist.

## Clarifications

### Session 2026-12-14

Answered with documented, reversible defaults (build-1000 rules).

- Q: Does MIDI import keep empty named tracks for every file? → A: No. It is an import option, off by default (`keepEmptyLanes`), so every existing import, its tracks and its hashes stay as they are. The lane round trip (MG-3584) and the chart parity work (MG-3570..3574) turn it on.
- Q: Which file tracks count as empty lanes on import? → A: In a format 1 file, a track after the first (the first is the conductor) that has a name and gives no score track. A format 0 file has one track and no lanes to keep.
- Q: What instrument and channel does a kept empty lane get? → A: The instrument and channel of a program change on that track when there is one; otherwise channel 1 (index 0), instrument 1 (program 0), or the GM drum channel when its name or song mark says drums. Its role comes from the song mark when present, else from its name when the name is a role name, else "drums" when its program change is on channel 10, else "other".
- Q: What does "a layout can declare up to 32 lanes" refuse? → A: A lane layout of more than 32 lanes is refused (`lane.too_many`) and nothing is added. The song itself keeps no hard limit (imports may hold up to 256 tracks); 32 is the size the lane features promise and test.
- Q: A layout lane's role is one of the song's track roles; can it be unknown? → A: No; roles are given as the song's role values, so only the instrument can be out of range. The refusal names the lane's 1-based position and its name.
- Q: Which channel does a declared lane get in the song? → A: Drum roles the GM drum channel; the others channels 1..16 without 10 in turn, as a starting value only. The real channels are given at export (MG-3582), so the song never refuses a 17th melodic lane.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A 27-lane chart keeps all its lanes (Priority: P1)

The pipeline's funk songs have 27 named lanes; several are empty in a given song (a horn section that rests the whole song).

**Why this priority**: lane positions are the identity the pipeline and the DAW template rely on; losing an empty lane shifts every lane after it.

**Independent Test**: a 27-lane song with lanes 5 and 27 empty; save, reopen, export, import with the option.

**Acceptance Scenarios**:

1. **Given** a song with 27 lanes, two of them empty, **When** it is saved and reopened, **Then** it has 27 lanes with the same IDs, names and order.
2. **Given** the same song, **When** it is exported to MIDI, **Then** the file has 28 tracks (conductor plus 27), each lane's name on its track, the empty ones with no notes.
3. **Given** that file, **When** it is imported with `keepEmptyLanes`, **Then** the song has 27 lanes in the same order with the same names; the two empty lanes are empty.
4. **Given** that file, **When** it is imported without the option, **Then** the result is exactly what import gave before this feature (25 lanes).

### User Story 2 - Declare a lane table before any note (Priority: P1)

**Why this priority**: the chart reader (MG-3570) and the 32-lane round trip need one way to set up lanes with stable IDs.

**Independent Test**: declare 32 lanes; declare 33.

**Acceptance Scenarios**:

1. **Given** an empty song, **When** a layout of 32 lanes is declared, **Then** the song has 32 empty tracks with new, distinct, non-zero IDs, in layout order, with the declared names, roles and instruments, and the IDs are returned in that order.
2. **Given** a layout of 33 lanes, **When** it is declared, **Then** it is refused with `lane.too_many` and the song is unchanged.
3. **Given** a layout with two lanes of one name, **When** it is declared, **Then** both are added (duplicate names are allowed, MG-3580).
4. **Given** a lane with an instrument outside 1..128 (stored 0..127), **When** declared, **Then** the layout is refused (`lane.invalid`, naming the lane's position and name) and the song unchanged.

### User Story 3 - Nothing else caps the lanes (Priority: P2)

**Why this priority**: Codex found limits that only look like lane limits; they must stay unrelated to capacity.

**Independent Test**: a 32-lane song with every lane locked and changed.

**Acceptance Scenarios**:

1. **Given** 32 locked lanes that all change, **When** the change is checked, **Then** it is refused; the text names eight locks and "and 24 more".
2. **Given** a 32-lane song, **When** it is validated, **Then** it has no error for the number of tracks.

### Edge Cases

- A named empty track on the conductor (first) track of a format 1 file: never a lane; it carries the title.
- A file track with notes on two channels: unchanged (one lane per channel, as before).
- An unnamed empty file track: not kept (nothing identifies it).
- An empty drum lane exported with instrument 0 has no channel event; on import it is a drum lane only when its name or song mark says so.
- A layout of 0 lanes: accepted, nothing added.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Saving and reopening a song MUST keep every lane, empty or not, with its ID, name, role, instrument and order (today's behaviour, now tested).
- **FR-002**: MIDI export MUST write every lane as a named track in lane order, empty lanes included (today's behaviour, now tested).
- **FR-003**: MIDI import MUST offer `keepEmptyLanes` (off by default). With it, each named track after the first of a format 1 file that gives no score track MUST become an empty lane at its file position, with the instrument, channel and role rules of the Clarifications.
- **FR-004**: Without the option, import MUST give exactly the result it gave before this feature.
- **FR-005**: A lane layout (each lane: name, role, instrument) of at most 32 lanes MUST add one empty track per lane with a new usable ID, in order, and return the IDs; more than 32 MUST be refused with `lane.too_many`, an instrument outside 0..127 (shown 1..128) with `lane.invalid`, and in both cases the song MUST stay unchanged.
- **FR-006**: The song model, validation, lock refusals and the role contracts MUST impose no lane limit at or below 32 (no error and no refusal caused by the count alone).

### Key Entities

- **Lane layout**: an ordered list of lane declarations (name, role, instrument), at most 32.
- **Empty lane**: a track with no notes and no controllers; it keeps its name, ID and place.

## Success Criteria *(mandatory)*

- **SC-001**: A 27-lane song with empty lanes keeps 27 lanes, names and order through save, reopen, export and import with the option (27 of 27).
- **SC-002**: Import without the option gives byte-identical song documents to before for every file (0 changed).
- **SC-003**: A 32-lane layout is accepted and a 33-lane layout refused, with the song unchanged after the refusal.

## Assumptions

- Tests are written and compiled, not run (build-1000 rules).
- The GUI is not changed: it already iterates the song's actual tracks (track mixer, track manager), read at integ 1ca4de95a.
- Channels and ports at export are MG-3582; the source route kept for parity is MG-3582 too.
