# Feature Specification: Lane export

**Feature Branch**: `feat/b1000-midi-export`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-3540: any song is exported with one named track per lane of a layout, in fixed order, without a limit of 16 parts: as one file, and as a folder with one
file per lane.

The owner, 2026-12-12: "i want to be able to build large comprehesive multlayered songs for an album in ableton ... export like 20 layers for each midi file ... 20 or 30 reusable instrutment configs in ableton ... i also need the midis to have more channels".

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: What happens to a part without a lane? → A: It is written after the lanes, so no music is lost, and the report names it.
- Q: Which channels do the lanes use? → A: A track and a channel are different things. Drum lanes use channel 10, the others take 1 to 9 and 11 to 16 in turn and start again
  after 15. A DAW plays each track with its own instrument, so that is harmless there; the report says when channels repeat. With the request to keep sounds the
  file is meant for one synthesizer, so more than 15 such lanes are refused.
- Q: Is this a second export beside the production export? → A: No. The lanes become the tracks of a temporary song, and the production export writes it: the song file,
  the stems and `stems.json`. See "Relation to other features".
- Q: Where is the tempo? → A: In the song file. The lane files hold none, and a small file `tempo.mid` holds the same tempo and metre for a person who imports only lane files.
- Q: When are two notes one doubled note? → A: Same key, different parts of one lane, starts not more than a 64th note apart. Inside one part nothing is joined.
- Q: When do two parts share a lane? → A: When the same phrase recognises both, as "GTR L MUTE" and "GTR L OPEN", or when the musician assigns them. A part that another phrase or
  only its role brings to an occupied lane gets its own track after the lanes.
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

- **FR-001**: The export MUST offer two forms with the same music: one type 1 MIDI file with the tempo, metre, key and section markers and then one track per lane, in the order
  and with the number and name of the layout; and a folder with that file and one file per lane with music. Every file MUST start at bar 1 with its silence kept.
  In the folder only the song file and `tempo.mid` may hold tempo and metre.
- **FR-002**: A part MUST be placed by, in this order: an assignment of the musician; the words of a lane that are in the part's name, most words first; the drum group of each note for drum parts; a free lane whose
  words name the family of the part's program (the sound); a lane of the same role that has no part yet. Singular and plural words are the same, and the sound decides between two
  lanes whose words fit equally well.
- **FR-003**: A part or drum group without a lane MUST be written on a track of its own after the lanes.
- **FR-004**: Every note of the exported parts MUST be written, except that a note doubled by another part on the same lane MUST be written once; the report MUST count these.
- **FR-005**: The report MUST say for every lane whether it holds a part, a split of a drum kit, a double of another lane or nothing; a lane whose notes equal those of another
  lane MUST be named as its double. It MUST say whose playing style notes have that several parts play
  together. The command MUST show only what needs attention unless the full list is asked for. It MUST also say for every part where it went and why, for every lane how many notes it has, and everything that was not written.
- **FR-006**: Empty lanes MUST be left out by default and kept on request; a lane's number MUST stay the same either way.
- **FR-007**: The number of lanes with music MUST NOT be limited to 16; channels MUST repeat only between tracks of a file that is meant for a DAW, and the report MUST say so.
- **FR-008**: Program changes and bank selects MUST be left out by default, because the instruments are chosen in the DAW; on request they MUST be kept, and then every lane that is no drum lane MUST have a channel
  of its own or the export MUST be refused. The report MUST state which.
- **FR-009**: The export MUST be offered as a command and as a tool for AI clients, which returns the file and writes nothing to disk.
- **FR-010**: A refused or failed export MUST leave no file. The song MUST NOT change, nothing MUST be sent anywhere, and every existing export MUST keep its bytes.
- **FR-011**: A song plan that says it is for a DAW MUST compile with more than 15 melodic tracks, and the two other places that give out channels (building a song, building
  one from a source song) MUST follow the same statement in the song; a plan without it and every stored song MUST behave as before.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A song with the 16 part names of the owner's current album songs is placed with 14 or more parts on lanes.
- **SC-002**: Notes in the song = notes in the file + doubled notes, in every test song.
- **SC-003**: A song with 30 parts gives 30 tracks with music.

## Assumptions

- The DAW names its tracks after the track names in the file. No DAW is started or tested here. Where Ableton Live takes the tempo from, and whether a tempo change survives
  an import, is described from its manual and is untested in Live.
- Sound previews and live output keep their limit of 16 channels.
- The window for this export comes later.

## Relation to other features

| Feature | Relation |
|---|---|
| MG-295 production export | Extended, not copied: its song file, stems and `stems.json` are written from the lane tracks. |
| MG-3481 clip start bend | Separate: it is about section clips. Lane files start at bar 1, so they hold every bend from the beginning. |
| MG-3482 one part as a clip with an audition sound | Separate: one part and one section with a sound file. Nothing of it is built here. |
| MG-2246 export without program changes | Its option for the production export is built here and used by both. |
| MG-3543 writing into a Live set | A study only; not used here. |
