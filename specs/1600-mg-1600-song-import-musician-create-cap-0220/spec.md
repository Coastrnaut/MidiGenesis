# Feature Specification: Import a song from ABC text or a JSON note list

**Feature Branch**: `feat/language-lane-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1600 (CAP-0220). ABC files and JSON note lists import into an editable song by going
through MGL validation, and invalid input is refused with the MGL diagnostic."

## Clarifications

### Session 2026-12-12

Resolved with reversible defaults under the standing autonomy rule, no owner question.

- Q: Which JSON note list is read? → A: `mg.theory.notes/1`, the list the product already exports; tempo, velocity,
  program, role and channel are optional additions.
- Q: What happens with ABC content the plan cannot hold? → A: Lyrics, decorations, grace notes, slurs and chord names are
  left out and counted in a message; anything that would change bars or pitches and is not supported is refused.
- Q: What if an ABC bar does not add up to the metre? → A: It is refused with the place of the bar line; only a short first
  or last bar and bars split by a repeat or a double bar may be short.
- Q: Where does a musician start the import? → A: On the command line as `midigenesis mgl import`; the plan and project
  then open in the workspace. A menu entry is not part of this feature.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Bring in an ABC tune (Priority: P1)

A musician has a tune in ABC notation and imports it. They get an MGL plan they can edit and a project with the same
notes.

**Independent Test**: import a short ABC tune and compare bars, pitches, starts and lengths with a hand-written list.

**Acceptance Scenarios**:

1. **Given** an ABC tune with a title, metre, unit length, tempo and key, **When** it is imported, **Then** the song has
   that title, metre, tempo and key and exactly the tune's notes, with key signature and bar accidentals applied.
2. **Given** a tune with a short first bar, ties, tuplets, broken rhythm, chords, rests, a repeat with two endings and
   two voices, **When** it is imported, **Then** each is written out as plain notes on the right beats.
3. **Given** ABC text with lyrics, decorations, grace notes or chord names, **When** it is imported, **Then** the notes
   import and a message names each kind of content that was left out and how often.

### User Story 2 - Bring in a JSON note list (Priority: P1)

A person has a note list in the product's published format (`mg.theory.notes/1`) and imports it.

**Independent Test**: import a two-voice list and compare the song's notes with the list.

**Acceptance Scenarios**:

1. **Given** a valid list, **When** it is imported, **Then** each voice is one track with exactly the listed notes.

### User Story 3 - Wrong input is refused by MGL (Priority: P1)

**Independent Test**: plant one invalid value per input and look at the diagnostic and the output folder.

**Acceptance Scenarios**:

1. **Given** a list with a pitch of 140, a velocity of 200, a length of 0 or two overlapping notes of one pitch,
   **When** it is imported, **Then** it is refused with the same MGL code the plan itself would get, the message names
   the note in the input, and no file is written.
2. **Given** text that is not ABC or not a note list, **When** it is imported, **Then** it is refused with an import code
   and the line where reading stopped.

### Edge Cases

- ABC notation this importer cannot read (a second tune in the file, voice overlays, free metre) is refused by name; it
  is never half imported.
- A file larger than the MGL document limit is refused before it is read in full.
- A small file can describe a huge song (many voices, large chords, repeated music, very long notes). It is refused at a
  stated limit before the memory or time is used.
- The song ends with a full bar; notes may not cross the end of the song.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The importer MUST turn the input into an MGL plan and take the song only from compiling that plan. It may
  not create song notes itself.
- **FR-002**: The plan MUST pass the same loading, validation and compile steps as any other MGL plan; their
  diagnostics are returned with their own codes and stop the import.
- **FR-003**: Each refusal MUST name the place in the input (ABC line and column, or the JSON path of the note).
- **FR-004**: The ABC reader MUST support the notation of contracts/import.md; content it leaves out MUST be reported
  with a count, and notation that would change the notes MUST be refused.
- **FR-005**: The JSON reader MUST read `mg.theory.notes/1` with the optional additions of contracts/import.md.
- **FR-006**: The command `midigenesis mgl import FILE` MUST write the plan and, when asked, the project; a refused
  import writes nothing.
- **FR-007**: Importing the same input twice MUST give identical bytes. Existing commands and their output stay the same.

- **FR-008**: The importer MUST refuse input above the limits of contracts/import.md (voices, notes, chord size, length)
  with an import code that names the limit. Each limit is checked before the memory is taken or the sum is computed.

### Key Entities

- **Import result**: the plan, the compiled song, the messages.

## Success Criteria *(mandatory)*

- **SC-001**: Every note of the test tunes and lists arrives with the expected start, length and pitch: 100%.
- **SC-002**: Each of the planted invalid inputs is refused with the expected code and no output file.
- **SC-003**: Changing one note in the written plan and compiling it changes only that note.

- **SC-004**: One planted input above each limit is refused with a text that names the limit.

## Assumptions

- "Editable song" means an MGL plan plus a project file; both can already be opened in the workspace, so no new
  workspace or window is needed.
- The note list format already published by the product is used instead of a second, new list format.
- ABC files come from the person; the test tunes are written for this feature, no existing song is copied.
