# Feature Specification: Set and see private marks (MG-4341)

**Feature Branch**: `spec/mg-4303-private-marks` (shared with MG-4303)

**Created**: 2026-12-23

**Status**: Approved (owner's yes of 2026-12-23 to MG-4303, stage 1)

**Input**: Part E of MG-4303: "a person sets, sees, settles and removes private marks in the window and on the command line, and reads the state before each send."

Words, codes, texts and the command forms are in [MG-4303](../4303-mg-4303-private-marks/spec.md) and its contracts.

## Clarifications

### Session 2026-12-23

- Q: Where in the window are marks set? → A: In one panel, "Private parts", for all four kinds; the track list offers the same for the chosen track.
- Q: How is a marked part shown without colour? → A: With the word "private" in the text of the track, section and note list, which a screen reader reads as well.
- Q: What does removing ask? → A: What becomes visible to AI features again. The safe answer is the preset one.
- Q: May an assistant's session remove a mark on the command line? → A: No.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Mark something in the window (Priority: P1)

A person chooses a track, some bars, a section or the whole song and marks it private.

**Why this priority**: without it nobody can use the protection.

**Independent Test**: set each of the four kinds with the mouse and with the keyboard only.

**Acceptance Scenarios**:

1. **Given** an open song, **When** the person marks a track, **Then** it takes at most 3 steps, the sign appears, and a text says what the mark does and what it doesn't do.
2. **Given** a marked song, **When** the person removes a mark, **Then** a question names what AI features could see again, and nothing changes without a yes.
3. **Given** requests were sent from this song earlier, **When** a mark is set, **Then** their date and kind are named, or that none is recorded.

### User Story 2 - Know before each send (Priority: P1)

**Why this priority**: a refusal without a reason looks like a fault.

**Independent Test**: open each AI place with a marked song and with an unmarked one.

**Acceptance Scenarios**:

1. **Given** a song without marks, **When** an AI place is open, **Then** a line says that no part of this song is marked private.
2. **Given** a marked song, **When** an AI place is open, **Then** the line says that nothing is sent and why, and where to change it.

### User Story 3 - The same on the command line (Priority: P2)

**Why this priority**: scripts and people without a window need the same protection.

**Independent Test**: list, add and remove a mark on a song.

**Acceptance Scenarios**:

1. **Given** a song, **When** a mark is added and listed, **Then** the list names its number, kind and place.
2. **Given** a mark, **When** it is removed without the confirming word or by an assistant's session, **Then** it is refused and the mark stays.
3. **Given** marks that can't be read, **When** the person settles them, **Then** the song is private as a whole through one normal mark.

### Edge Cases

- A classic song file without a history: the same panel; the marks are saved with the file.
- Two windows on one song: a mark set in one counts in the other at the next send.
- A section label that occurs twice: the person chooses which one, or all.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A person MUST be able to mark a track, bars of chosen or all tracks, a section and the whole song, by mouse and by keyboard (MG-4303 FR-001).
- **FR-002**: Marked parts MUST be visible in the panel, the track list, the section list and the note view, in words as well.
- **FR-003**: Removing MUST ask and name what becomes visible; the preset answer keeps the mark (MG-4303 FR-003).
- **FR-004**: Setting MUST show what the mark does and doesn't do and name earlier sends (MG-4303 FR-004, FR-030).
- **FR-005**: Each AI place of MG-4303's contract MUST show the line for the present state, without waiting for a click (MG-4303 FR-025).
- **FR-006**: The command line MUST offer list, add, remove and settle, with readable and machine-readable output, and MUST record who ran it.
- **FR-007**: A command run by an assistant's session MUST NOT remove or settle a mark.
- **FR-008**: The feature MUST appear in the lists that name every action, command and shortcut of the program.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Marking a track takes at most 3 steps by mouse and by keyboard.
- **SC-002**: 100% of the AI places in the contract show the line, in tests of the person's way.
- **SC-003**: Each planted fault of the contract's table for window and command line makes its test fail.
- **SC-004**: The lists of actions, commands and shortcuts name Private parts and the four commands; the tests that compare these lists with
  the program pass (FR-008).

## Assumptions

- The question about a marked name in the person's own sentence belongs to stage 2: a marked song sends no sentence in stage 1.
