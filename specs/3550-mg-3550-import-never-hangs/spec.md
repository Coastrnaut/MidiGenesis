# Feature Specification: turning a MIDI file into a song never hangs

**Feature**: MG-3550 | **Created**: 2026-12-13 | **Status**: Draft
**Source**: second reading of the import group (lead, 2026-12-12). Nearest: MG-1601 (limits), MG-879 (plausibility warnings), MG-830 (keys
and markers).

## Background

A MIDI file within the limits can have four million events. When very many of them are tempo changes, time signatures, key signatures or
instrument changes, turning the file into a song takes a time that grows with the square of their number: hours for a file that is read in a
second. A file with extremely late events can also get a negative bar number.

**What this covers**: only the conversion, from the events of the file to the song. Playing, drawing, saving or analysing a song that has a
million tempo changes is not covered and may still be slow.

## Clarifications

### Session 2026-12-13

Answered with documented, reversible defaults (no owner question needed).

- Q: Is a file with impossibly many bars refused? → A: No, what is accepted stays as it is; only the bar number is limited (FR-003)
- Q: How is "never hangs" checked without a fixed speed of the computer? → A: By the time limit of the test; the old way needs hours for the same files
- Q: Does setting many changes at once replace the changes that are already there? → A: Only those at the same place, as one by one (FR-004)

## User Scenarios & Testing

### User Story 1 - A strange file opens or is refused, but the program goes on (Priority: P1)

A musician opens a file in which a program has drawn a tempo curve with hundreds of thousands of points. The file becomes a song.

**Why this priority**: today the program looks frozen and unsaved work is in danger.

**Independent Test**: convert made files with one million events of each kind.

**Acceptance Scenarios**:

1. **Given** a file with one million tempo changes spread over two tracks, **When** it is opened, **Then** the song has them in order of time.
2. **Given** a file with one million time signatures, key signatures with and without an exact key text, markers or instrument changes,
   **When** it is opened, **Then** the song is there with the same warnings as before.

### User Story 2 - Ordinary files stay the same (Priority: P1)

**Why this priority**: the notes and the score hash of songs must not change.

**Independent Test**: compare with the old way, change by change, on made lists.

**Acceptance Scenarios**:

1. **Given** several tempo changes or time signatures at the same place, **When** the file is opened, **Then** the last one counts, as before.
2. **Given** any list of changes, **When** it is set at once or one after the other, **Then** every position has the same bar, tempo and metre.

### Edge Cases

- A position so late that its bar number would not fit: the bar number stops at 2,000,000,000 and is never negative.
- An invalid time signature keeps its warning and is left out, as before.
- An empty list changes nothing.

## Requirements

### Functional Requirements

- **FR-001**: Converting a file of at most four million events MUST take a time that grows no faster than the number of events times its
  logarithm, for tempo changes, time signatures, key signatures, exact key texts, markers, instrument changes and notes.
- **FR-002**: For every file whose last bar is at most 2,000,000,000 the song and the warnings MUST be the same as before.
- **FR-003**: A bar number (the first bar is 0) MUST never be negative; it stops at 2,000,000,000.
- **FR-004**: Many tempo changes or time signatures MUST be settable at once, with the same result as one after the other; when one is invalid,
  nothing is changed and the error is the one of that change. The list that is set may be the one the song already has; then nothing changes.

### Key Entities

- **Tempo and metre list of a song**: one change per place, in order of time.

## Success Criteria

- **SC-001**: One million events of each kind of FR-001, notes among them, are converted within the 120 seconds the test has for all of them.
- **SC-002**: 200 made lists give the same positions in the old and the new way.

## Assumptions

- Only the conversion is in scope (see Background). What other parts of the program do with a song of a million tempo changes is not.
- The limits of the reader stay as they are.
