# Feature Specification: Marked music stays marked (MG-4340)

**Feature Branch**: `spec/mg-4303-private-marks` (shared with MG-4303)

**Created**: 2026-12-23

**Status**: Approved (owner's yes of 2026-12-23 to MG-4303, stage 1)

**Input**: Part D of MG-4303: "edits, copies, exports and answers of an AI keep the protection of marked music."

Words, codes and rules are in [MG-4303](../4303-mg-4303-private-marks/spec.md).

## Clarifications

### Session 2026-12-23

- Q: How is a copy recognised? → A: By the music: new notes that repeat at least three notes of a marked part one after another in a track, with the same steps, distances and lengths, also at another pitch. A marked part of one or two notes is recognised at the same pitch or octaves of it. Every result of an offline variation counts. When a plan or chart is read again, a repeated figure is no copy (MG-4303 FR-015 holds there).
- Q: What happens when it isn't certain whether something is a copy? → A: It is marked. A mark too many can be removed; a mark too few can't be taken back.
- Q: Does an export leave anything out? → A: No. MIDI, sheet music and audio are complete and a message says that they hold private parts. Chart and plan text also gets a fixed line that MidiGenesis recognises.
- Q: What about a MIDI file made from a marked song that comes back in? → A: A MIDI file can't carry the mark. An import over a song with marks asks; a new song from a MIDI file has no mark, and the guide says so.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Moving and copying music keeps it private (Priority: P1)

A person marks bars 9 to 12, inserts two bars before them, and copies the part to bar 30. Both places are private.

**Why this priority**: editing is what a person does all the time; a mark that stays behind opens the music.

**Independent Test**: do each edit on a marked song and look which bars are private afterwards.

**Acceptance Scenarios**:

1. **Given** marked bars, **When** bars are inserted or deleted before them or a section is moved, **Then** the marked range moves with the music.
2. **Given** marked bars, **When** bars are inserted inside, **Then** they are private too.
3. **Given** marked music, **When** it is copied, repeated, duplicated as a track or varied offline, **Then** the new place is private in the same step.
4. **Given** marked music, **When** it is pasted into another song, or a new song is made from this one, **Then** the new place there is private.

### User Story 2 - Files keep the warning (Priority: P2)

**Why this priority**: a plan file in a project folder can be opened by an assistant.

**Independent Test**: export every format from a marked song.

**Acceptance Scenarios**:

1. **Given** a marked song, **When** chart or plan text is written, printed or formatted again, **Then** it holds the fixed line.
2. **Given** a marked song, **When** MIDI, sheet music or audio is written, **Then** the file is complete and the person reads that it holds private parts.
3. **Given** an older version without the mark, **When** it is exported or saved as a song of its own, **Then** the present marks count.
4. **Given** a marked song, **When** a MIDI file is imported over it and the question whether the result is private gets no answer, **Then** the import stops and the song is unchanged (FR-006).

### User Story 3 - An AI answer can't change a marked part (Priority: P1)

An answer arrives for a request that was sent before the mark was set.

**Why this priority**: otherwise private music could be overwritten or taken over without the person noticing.

**Independent Test**: take over an answer after setting a mark.

**Acceptance Scenarios**:

1. **Given** an answer that changes a marked part, **When** it is taken over, **Then** it is refused with the reason and the song is unchanged.
2. **Given** an answer that changes only other parts, **When** the person takes it over, **Then** it works and the mark stays.

### Edge Cases

- A person deletes the marked track: the mark goes; undo brings it back.
- A person deletes all marked bars: the mark goes with them; undo brings it back.
- A copy shorter than three notes of a longer marked part isn't recognised by its music. The person who copies with the piano roll's own copy command is covered all the same.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A marked range MUST follow its music when bars are inserted or deleted or a section is moved (MG-4303 FR-014).
- **FR-002**: Every step that stores a version MUST mark copies of marked music (Clarifications), whichever tool made them; reading a plan
  or chart again follows MG-4303 FR-015.
- **FR-003**: Copies into another song and new songs made from a marked song MUST carry a mark there.
- **FR-004**: Chart and plan text from a marked song MUST carry the fixed line, and reading and formatting it again MUST keep the line (MG-4303 FR-016).
- **FR-005**: Every export of a song, version, draft or candidate with marks MUST tell the person that it holds private parts, in the window and on the command line.
- **FR-006**: An import over a song with marks MUST offer two answers: import as private as a whole, or stop. Without an answer it MUST stop.
- **FR-007**: A version made by an AI, a role or an assistant MUST NOT change a marked part (MG-4303 FR-027).
- **FR-008**: Songs without marks MUST be stored and exported byte for byte as before.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After each of at least 10 kinds of edit, 100% of the marked music is still private at every place where it occurs.
- **SC-002**: Every text export of a marked song holds the line; for a song without marks 0 bytes change.
- **SC-003**: Each planted fault of the contract's table for edits, exports and answers makes its test fail.

## Assumptions

- The check compares two versions at the place where a version is stored, so a future editor is covered without knowing the rule.
