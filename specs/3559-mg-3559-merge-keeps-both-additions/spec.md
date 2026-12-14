# Feature Specification: What two versions each added stays separate when they are merged

**Feature Branch**: `feat/b1000-album-app` (ledger id MG-3559)

**Created**: 2026-12-13

**Status**: Draft

**Input**: User description: "Tracks, notes and sections that two versions each added stay separate when merged: both tracks with their
own notes, bends, sound, mark and engine record; the same for everything with a running number; references follow a new number; merges
without such additions stay byte-identical; the same track added in both by the same earlier step stays one, if the app can know that."

## Background

Every track and every note of a song has a number, and the song hands out the next free one. After a song splits into two versions, both
go on counting from the same number. If each version adds a track, both tracks have the same number. The merge then takes them for one
track: it asks which header to keep, and the notes of both end up in one track.

### What can have the same number

| Item | Known by | Can two new ones be mixed up? |
|---|---|---|
| Track | running number, shared with notes | Yes: two tracks, or a track here and a note there |
| Note | running number, shared with tracks | Two notes: handled since MG-384. A note and a track: yes |
| Chord | its place in the song | No. Two chords at one place are a question to the person |
| Section | its first bar | No. Two sections at one bar are a question |
| Wish of the person (constraint) | a name | No. Two with one name are a question |
| Region lock | name "rl1", "rl2", … | No. Locks of the other version are not merged; those here name tracks of this version, whose numbers never change |
| Motif | a name | No running number; motifs of the other version are not merged |
| Lane of a DAW set | position or name of the track, in a file of its own | No number is used. Two tracks with one name are refused there with a message |
| Sound mark, engine record | number of the track | They follow their track |

## Clarifications

### Session 2026-12-13

Answered by the agent with reversible defaults; no question went to the owner.

- Q: Which of two items with the same number gets a new one? → A: The one that comes from the other version. Locks, files and open
  windows of the current version keep working.
- Q: When are two new tracks the same track? → A: When everything is equal: number, name, sound, all notes with their numbers. One
  different note makes two tracks. Two parts side by side can be joined by hand; two parts mixed into one cannot be taken apart.
- Q: Does a note that both versions added differently still become two notes? → A: Yes, as before, and with the same new numbers as
  before when only notes were added and the whole song is merged.
- Q: What is remembered when only a part of the other version is merged? → A: The new numbers of everything the other version added,
  also of what was left out. So a left-out track is never taken for another one later.
- Q: What about merges that were made before this feature? → A: They have no remembered numbers and are not repaired. The next merge of
  such a line works as it did.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Both versions added a track (Priority: P1)

A person adds a string part in one version and an organ part in another one, and merges them. The song has both parts.

**Why this priority**: today the two parts become one, and nobody is told.

**Independent Test**: add a track in each of two versions, merge both ways, count tracks and notes.

**Acceptance Scenarios**:

1. **Given** strings with 8 notes here and an organ with 6 notes there, both with the same number, **When** they are merged, **Then** the
   song has strings with 8 and an organ with 6 notes, and there is no question.
2. **Given** that the organ has bends, a sound only for listening here, and a record of its engines, **When** it is merged, **Then** it
   keeps all of them and the strings keep theirs.
3. **Given** that both tracks use the same MIDI channel, **When** they are merged, **Then** the one that came gets a free channel, so
   each keeps its own sound and bends.
4. **Given** a new track here and a new note there with the same number, or the other way round, **When** they are merged, **Then** both
   are in the song.

### User Story 2 - The same track in both versions (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a track that was added before the versions split, **When** they are merged, **Then** it is there once.
2. **Given** two new tracks that are the same in everything, number and notes included, **When** the versions are merged, **Then** the
   track is there once.
3. **Given** two new tracks that came from the same command but differ in one note, **When** they are merged, **Then** both are there.

### User Story 3 - Merge again after more work (Priority: P2)

A person merges an idea into the main version, goes on working on the idea, and merges it again.

**Acceptance Scenarios**:

1. **Given** an organ that got a new number in the first merge, **When** a note is added to the organ in the idea and it is merged
   again, **Then** the note is in the organ of the main version, and the strings stay as they are.
2. **Given** the same, **When** the main version is merged back into the idea, **Then** the idea has the organ once and gets the strings.

### Edge Cases

- Both versions added a track with the same name: both keep it.
- All 15 channels for pitched tracks are in use: the track that came keeps its channel and shares it, as any two tracks can.
- Two drum tracks share the drum channel, as everywhere in the app.
- Only some tracks or bars are merged: the choice names the tracks as the other version knows them.
- The other version's new track is not taken this time (only some tracks are merged). It stays out, as everything that was left out of a
  merge. When the other version changes it later, the next merge asks about it and never puts its notes into another track.
- The other version adds a note in locked music, and its number is in use here: a question with "keep current" only, as for any other
  note there. Until now the whole merge was refused.
- The note about numbers of an earlier merge is missing or cannot be read: the merge works as without it.
- An older program opens the merged song as any other. It keeps the remembered numbers and does not use them.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When both versions added a track, the merged song MUST have both tracks, each with all its own notes, bends, controllers,
  sound, mark "only for listening here" and engine record. There MUST NOT be a question about them.
- **FR-002**: A new track and a new note with the same number MUST both be in the merged song, whichever version has which.
- **FR-003**: What the current version added MUST keep its numbers. What comes from the other version gets a new number when its number is
  in use, and the result MUST name old and new number of everything that came in with a new one.
- **FR-004**: Everything in the song that names a track by its number MUST follow a new number: mark, engine record, region locks and
  the place of each note. The chosen tracks of a partial merge MUST mean the tracks of the other version.
- **FR-005**: When both added a pitched track on the same MIDI channel, the one that comes MUST get the lowest free channel. When none is
  free it keeps its channel.
- **FR-006**: A merge in which not both versions added something MUST give the same bytes as before this feature.
- **FR-007**: A track that was there before the split, or that is the same in both versions in everything, numbers and notes included,
  MUST be there once. Two new tracks that differ in anything MUST both be there, also when the same command made them: the song does not
  record which command made a track.
- **FR-008**: New numbers MUST be remembered in the merged song, with the version that they belong to, also for what was left out. A later merge between the two lines
  of work, in either direction, MUST find the same tracks and notes by it.

- **FR-009**: The same rules MUST count when a candidate of an assistant is taken, as a whole or in part. What is checked there about the
  taken notes (clashes, notes outside the selection) MUST look at the right notes, whatever number they have.

### Key Entities

- **Remembered numbers**: for a version that was merged, the list of its numbers that are different in the merged song.

## Success Criteria *(mandatory)*

- **SC-001**: Two versions that each add a track (8 and 6 notes) give two tracks with 8 and 6 notes, merged in both directions.
- **SC-002**: In 300 made-up pairs where both versions add tracks and notes, the merged song has every added track and note of both, and
  no number twice.
- **SC-003**: Merges without additions in both versions give the same song fingerprint with the program before and after.

## Assumptions

- Sections and chords have no running numbers. Two sections that overlap but start at different bars are refused today with a message,
  and nothing is written; this stays.
- Found on the way and not part of this feature: region locks and motifs of the other version are not merged; no command can answer a
  question of a merge (only the app can); when only the other version added a track and the songs have no plan, its engine record is not
  taken (FR-006 keeps that as it is).
- Evidence: `core.workspace_selective_merge_standalone` (extended). Written, not run; the run is deferred to the final test run. The hand
  trial is recorded in quickstart.md.
