# Feature Specification: Lane export

**Feature Branch**: `feat/b1000-midi-export`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-3540: any song is exported to one MIDI file with one named track per lane of a layout, in fixed order, without a limit of 16 parts.

The owner, 2026-12-12: "i want to be able to build large comprehesive multlayered songs for an album in ableton ... export like 20 layers for each midi file ... 20 or 30 reusable instrutment configs in ableton ... i also need the midis to have more channels".

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: What happens to a part without a lane? → A: It is written after the lanes, so no music is lost, and the report names it.
- Q: Which channel do the lanes use? → A: All use channel 1, the one a fresh instrument listens to. The request to keep sounds restores the parts' channels and program changes.
- Q: When are two notes one doubled note? → A: Same key, different parts of one lane, starts not more than a 64th note apart. Inside one part nothing is joined.
- Q: May two parts share a lane because they have the same role? → A: No. A role fills a free lane only; words and assignments may put several parts on one lane on purpose.
- Q: How does a song plan say that it is for a DAW? → A: By the word `REPEAT` in its channel setting; the exact form is in the plan documents. Nothing is derived from the number of tracks.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One file for the DAW set (Priority: P1)

A musician exports a song with the layout "industrial-26" and drags the file into the DAW: every part lies on the lane where its instrument is.

**Why this priority**: this is the step from a song to a produced track.

**Independent Test**: export a hand-written song with guitars, drums and an unknown part; read the file with an independent reader.

**Acceptance Scenarios**:

1. **Given** a song with the parts "GTR L MUTE", "GTR L OPEN", "BASS", "KIT" and "LEAD", **When** it is exported with "industrial-26", **Then** the guitars are on "12 Guitar left chug", the bass on "09 Picked bass", the lead on "17 Lead synth", and the kit is divided over kick, snare, hats, cymbals, toms and percussion.
2. **Given** a part that no lane fits, **When** the song is exported, **Then** the part is written on a track of its own after the lanes, and the report names it.
3. **Given** the wish for a fixed track count, **When** empty lanes are kept, **Then** the file has all 26 lanes in the order of the layout.
4. **Given** any song, **When** it is exported, **Then** every note of the song is in the file or is listed as a doubled note that is written once.
5. **Given** a layout with 30 lanes and a song with 30 parts, **When** it is exported, **Then** 30 tracks with music are written.

### User Story 2 - Put a part where I want it (Priority: P2)

The musician decides that the voice line belongs on the lead lane.

**Why this priority**: names and roles are only a guess.

**Independent Test**: assign one part to a lane by its number and compare.

**Acceptance Scenarios**:

1. **Given** a part without a lane, **When** it is assigned to lane 17, **Then** its notes are on lane 17 and the report says "assigned".
2. **Given** an assignment to a lane that does not exist, **When** the export is asked for, **Then** it is refused and nothing is written.

### User Story 3 - Plan a song with more than 15 melodic tracks (Priority: P3)

A song plan for a DAW may name 20 or 30 tracks; channel numbers then repeat.

**Why this priority**: today such a plan is refused, although a DAW does not need different channels.

**Independent Test**: compile a plan with 20 melodic tracks that says that it is for a DAW, and the same plan without that statement.

**Acceptance Scenarios**:

1. **Given** a plan with 20 melodic tracks that says it is for a DAW, **When** it is compiled, **Then** the song has 20 tracks and no refusal.
2. **Given** the same plan without the statement, **When** it is compiled, **Then** it is refused as today, and the message names the statement.

### Edge Cases

- Two parts on one lane play the same key at the same moment, as a layered guitar does: one note is written, as long and as loud as the longer and the louder one; the report counts it.
- Two parts on one lane both move the same controller: a track can hold one course only; the first part's is written and the report names the other.
- A muted part is exported and marked as muted in the report; it can be left out on request.
- A song without notes: refused, nothing written.
- An existing file: refused unless replacing is asked for.
- A drum part whose group has no lane: these notes go to a track of their own after the lanes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The export MUST write one type 1 MIDI file: first the tempo, metre, key and section markers, then one track per lane in the order and with the number and name of the layout.
- **FR-002**: A part MUST be placed by, in this order: an assignment of the musician; the words of a lane that are in the part's name, most words first; the drum group of each note for drum parts; a lane of the same role that has no part yet.
- **FR-003**: A part or drum group without a lane MUST be written on a track of its own after the lanes.
- **FR-004**: Every note of the exported parts MUST be written, except that a note doubled by another part on the same lane MUST be written once; the report MUST count these.
- **FR-005**: The report MUST say for every part where it went and why, for every lane how many notes it has, and everything that was not written.
- **FR-006**: Empty lanes MUST be left out by default and kept on request; a lane's number MUST stay the same either way.
- **FR-007**: The number of lanes with music MUST NOT be limited to 16; all lanes MUST use the same channel by default, so that each track stands alone.
- **FR-008**: Program changes and bank selects MUST be left out by default, because the instruments are chosen in the DAW; on request they and the parts' channels MUST be kept. The report MUST state which.
- **FR-009**: The export MUST be offered as a command and as a tool for AI clients, which returns the file and writes nothing to disk.
- **FR-010**: A refused or failed export MUST leave no file. The song MUST NOT change, nothing MUST be sent anywhere, and every existing export MUST keep its bytes.
- **FR-011**: A song plan that says it is for a DAW MUST compile with more than 15 melodic tracks; a plan without this statement and every stored song MUST behave as before.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A song with the 16 part names of the owner's current album songs is placed with 14 or more parts on lanes.
- **SC-002**: Notes in the song = notes in the file + doubled notes, in every test song.
- **SC-003**: A song with 30 parts gives 30 tracks with music.

## Assumptions

- The DAW names its tracks after the track names in the file. No DAW is started or tested here.
- The window for this export comes later.
