# Feature Specification: Estimate sections and chords of an imported MIDI file

**Feature**: MG-1602 | **Created**: 2026-12-12 | **Status**: Draft
**Source**: CAP-0220 part 3, AC-3. Nearest: MG-017 (markers become sections), MG-920 (form segmentation), MG-2234 (opening a file).

## Background

Markers of a MIDI file become sections. Files of other programs often have none; then the song has no sections, and it never has chords, because a MIDI
file has no common way to name them. The section and harmony tools then have nothing to work with.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Is the estimate also offered after the import, for the open song? → A: No; only with the import
- Q: What removes the mark? → A: Setting the symbol, also to the same one; moving or locking does not
- Q: Does the file menu's import estimate? → A: No; the panel "Develop an idea" and the command line offer the choice
- Q: Are inversions named? → A: No; every estimated chord is in root position

## User Scenarios & Testing

### User Story 1 - Get a first map (Priority: P1)

A musician imports an arrangement without markers and asks for an estimate. The song has sections and a chord map to start from.

**Why this priority**: section and harmony tools are empty without it.

**Independent Test**: import a file with two clearly different parts and known chords, with the estimate, and compare.

**Acceptance Scenarios**:

1. **Given** a file without markers with the parts A (8 bars), B (8 bars), A (8 bars), **When** it is imported with the estimate, **Then** the song has three
   sections that begin at bars 1, 9 and 17, and the first and the last share a letter.
2. **Given** the same file, **Then** the chord map names the chord of each bar.
3. **Given** a file with markers, **When** it is imported with the estimate, **Then** its sections are those of the markers, and only the chords are estimated.
4. **Given** any file, **When** it is imported without asking for the estimate, **Then** the song is the same as before this feature.

### User Story 2 - See that it is a guess (Priority: P1)

Everywhere the musician reads an estimated chord, it is marked. A chord they set or confirm themselves loses the mark.

**Why this priority**: a guess that looks like a fact misleads the person and the assistant.

**Independent Test**: read the chord map in the harmony lane, in the chord list and in what the assistant is given; change one chord.

**Acceptance Scenarios**:

1. **Given** an estimated chord, **When** it is shown, **Then** the word "estimated" stands with it.
2. **Given** an estimated chord, **When** the person sets its symbol, to another or to the same one, **Then** the mark is gone, also after saving and opening.

### Edge Cases

- A bar without notes, or with too little to tell a chord (one pitch, or notes that fit no chord), gets no chord.
- Drums count for sections and not for chords.
- The same music from begin to end: from 16 bars on it is cut into blocks of 8 bars with one letter; a shorter song is one section.
- A song of more than 1024 bars or without notes: nothing is estimated.
- A part of fewer than 4 bars is joined to its neighbour.

## Requirements

### Functional Requirements

- **FR-001**: The estimate MUST be made only when the person asks for it, per import.
- **FR-002**: With the estimate, a song without sections MUST get sections that cover all its bars, from changes in which tracks play how much and, when that
  shows none, from changes in the pitches. Sections with the same letter sound alike.
- **FR-003**: With the estimate, a song without chords MUST get a chord map with at most one chord per half bar, from the notes that sound.
- **FR-004**: Sections and chords that the file or the person gave MUST NOT be changed; notes are never changed.
- **FR-005**: Each estimated chord MUST be marked as estimated in the saved song, the harmony lane, the chord list, the version comparison and what the assistant reads.
- **FR-006**: Setting a chord's symbol, also to the same one, MUST remove its mark.
- **FR-007**: The import MUST say how many sections and chords were estimated.
- **FR-008**: The same file MUST always give the same estimate.
- **FR-009**: The choice MUST be offered in the Studio's "Develop an idea" panel and as `--estimate` in the import into a song folder.

### Key Entities

- **Chord**: gains a mark "estimated", off for all chords so far.

## Success Criteria

- **SC-001**: In the test song of User Story 1 all 3 section starts and all 24 chord roots are right.
- **SC-002**: 100% of the chords made by the estimate carry the mark.
- **SC-003**: Songs saved before this feature keep their content and their fingerprint.

## Assumptions

- The estimate is an opt-in, by the lead's decision of 2026-12-12.
- Sections need no mark of their own: their names are only letters with a number (A1, B1, A2), their type is "custom", and the import says that they are estimated.
- The estimate is a starting point; its accuracy on real songs is not measured here.
- Roman numerals stay empty for estimated chords, as for chords a person types.
