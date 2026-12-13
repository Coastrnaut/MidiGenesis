# Feature Specification: A tempo stated in another beat unit

**Feature Branch**: `feat/b1000-commands`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1408 AC-3: a tempo stated in another beat unit (for example "dotted quarter = 60" in 6/8) is converted to quarter-note BPM (90) and the tempo note
shows both the stated and the converted value. Test `core.brief.tempo_beat_unit` [fail: the number is taken as quarter-note BPM unchanged (60)].

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Which note values? → A: Whole, half, quarter, eighth and sixteenth, each also dotted; the British names semibreve, minim, crotchet, quaver and semiquaver; and
  the signs ♩ and ♪, each also with a dot.
- Q: Which forms? → A: `UNIT = N`, also with "BPM" after the number, and `UNIT at N BPM`. The form with "at" needs one dotted
  value or the word "note": "the second half at 120 BPM" names a part of the song, and "eighth notes at 120 BPM" names a rhythm.
- Q: Which number is stored? → A: Quarter notes per minute, as everywhere in the program.
- Q: Does the metre change the conversion? → A: No. The note value alone decides. "6/8 at 60 BPM" without a note value keeps its reading of today.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The tempo as written in the score (Priority: P1)

A musician writes "a slow jig in 6/8, dotted quarter = 60". The song must run at 60 dotted quarters, which is 90 quarters a minute.

**Why this priority**: today the number is not read, or it is read as 60 quarters, and the song is a third too slow.

**Independent Test**: read a list of phrases and compare the number of quarters per minute with a table worked out by hand.

**Acceptance Scenarios**:

1. **Given** "dotted quarter = 60 in 6/8", **When** the brief and the prompt are read, **Then** both give 90 BPM, and the tempo note shows "dotted quarter = 60" and 90.
2. **Given** "half note = 70", "eighth = 180" and "quarter = 96", **When** they are read, **Then** the tempo is 140, 90 and 96.
3. **Given** "the second half at 120 BPM" or "driving eighth notes at 120 BPM", **When** it is read, **Then** the tempo is 120.
4. **Given** a text that the program reads today, **When** it is read again, **Then** the tempo is the same.

### Edge Cases

- "Half = 16 bars" and "half = 50%" state no tempo.
- A range ("dotted quarter = 60-66") is read as its middle and then converted.
- A converted tempo outside the range of a brief or of the planner is treated like any other tempo outside that range.
- Several tempos in one text: a prompt takes the first one and says so. The text of a brief prefers a phrase with "BPM" over one without, as before;
  "dotted quarter = 60" without "BPM" therefore gives way to a later "120 BPM" there.
- The tempo field of a brief always wins over the text.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A tempo written with a note value MUST be converted to quarter notes per minute, in the text of a brief and in a prompt.
- **FR-002**: The tempo note of `generate` and of the offline planner MUST show the words as written and the converted value.
- **FR-003**: Both readers MUST use one table of note values and one set of forms.
- **FR-004**: Every text without a note value in one of the two forms MUST give the same tempo as before.
- **FR-005**: The older prompt reading that a stored benchmark uses MUST NOT change.

## Success Criteria *(mandatory)*

- **SC-001**: Every phrase of the hand-made table gives its tempo in both readers.
- **SC-002**: The existing tempo phrases keep their numbers.

## Assumptions

- Other languages and metric modulations ("quarter = dotted quarter") are not read.
