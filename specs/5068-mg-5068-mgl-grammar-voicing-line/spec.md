# Feature Specification: The VOICING line of the MGL grammar is right

**Feature Branch**: `feat/small-s1-music-language`

**Created**: 2027-01-01

**Status**: Draft

**Input**: MG-5068. "The VOICING line matches what the compiler accepts, checked by a test."

## The problem

MG-4837 rewrote the VOICING text of `docs/mgl/grammar.md`. Read against the program, its five words, their shapes and the
tracks they reach are right. One condition is missing: only a chord of three or more different notes that start together takes a
shape, and a chord also stays when a shaped note would fall on a note that still sounds. The text stands twice on the page, and no
test compares it with the program, so it can go wrong again.

## Clarifications

### Session 2027-01-01 (default, reversible)

- Q: Is the program or the page right where they differ? → A: The program; its chords are in songs already made, so only the page changes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The page says what VOICING does (Priority: P1)

A person who writes a plan reads the VOICING lines and gets the chords they describe.

**Why this priority**: it is the whole feature.

**Independent Test**: read the lines; compare each word with the chord that the program makes of C4 E4 G4 B4 and of C4 E4 G4.

**Acceptance Scenarios**:

1. **Given** the five words on the page, **When** a plan uses each, **Then** the program accepts it, and it refuses any other word.
2. **Given** a chord of four notes and one of three, **When** each word shapes them, **Then** the notes are those that the page describes.
3. **Given** a chord of two notes, **When** any word is set, **Then** the chord stays, as the page now says.

### Edge Cases

- C4 E4 C5 counts as two different notes (an octave is no new note) and stays.
- `CLOSE` on a chord that is already close changes nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Both places of the page MUST name exactly the words that the program accepts after `VOICING`.
- **FR-002**: Both places MUST say when a chord stays as the engine played it: fewer than three different notes that start together, no
  room in the track's `REGISTER`, or a shaped note that would meet a note that still sounds.
- **FR-003**: A test MUST fail when a word is added to or taken from either side, or when a shape differs from the page's words.
- **FR-004**: The program's behaviour, notes and songs MUST stay as they are.

### New sentence on the page

"Only a chord of three or more different notes that start together takes a shape (an octave is no new note). A chord without room in the
track's `REGISTER`, or whose new notes would meet a note that still sounds, stays as the engine played it."

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 of 5 words and 10 of 10 shapes (five words, two chords) agree between page and program.
- **SC-002**: Both places of the page have the same VOICING text.

## Assumptions

- No risk area, so no planted fault (decision 494).
- That the page carries its reference twice is not changed here.
