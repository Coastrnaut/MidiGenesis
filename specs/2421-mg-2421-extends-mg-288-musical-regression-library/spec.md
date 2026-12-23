# Feature Specification: MG-2421 Declared exceptions survive a song.mid round trip (extends MG-288)

**Feature Branch**: `feat/r7-g007-privacy` (spec directory `2421-mg-2421-extends-mg-288-musical-regression-library`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2421 (extends the passed MG-288 musical regression library). AC-1: keep declared exception through
midi round trip @ song.mid [test-addition]. Test backlog.r8_148.ac01 [fails when MG-288 behaviour is reverted]."

## Clarifications

### Session 2026-12-22

- Q: How is a declaration written in the MIDI file? → A: As a text event "mg:declare <name> <value>" (name is tensions, swing
  or style), in the first track at tick 0, beside the existing chord marks; the names map to the song's declarations
  "analysis.tensions", "analysis.swing" and "analysis.style".
- Q: Does the round trip need song marks to be switched on? → A: Yes. Declarations travel only when song marks are requested,
  like chords and part roles; a plain export stays byte-identical and its re-import has no declarations.
- Q: Which verdicts must match after the round trip? → A: The three MG-288 exception checks (tensions.planned_ninths and
  swing.declared_reads_straight, which rest on declarations, and style.power_riff_parallels), computed on the re-imported
  songs, must equal the verdicts on the original songs (all PASS); the declared style is compared as text.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A declared exception is still declared after export and re-import (Priority: P1)

A song can declare intentional departures that the metrics must not count as faults: planned chord tensions (for example a
ninth), a swing feel, or a style whose rules allow what common practice flags (parallel fifths in a power riff). The MG-288
regression library proves the metrics honour these declarations. When the person exports the song as song.mid with song marks
and opens that file again, the declarations must come back, so the metrics read the re-imported song the same way. Today the
MIDI file keeps chords and part roles but not these declarations: after the round trip planned ninths read as wrong notes and
swung eighths read as syncopation.

**Why this priority**: it is the whole AC-1.

**Independent Test**: take the library's declared-exception songs (planned ninths, swung line, power riff with a declared
electronic style), export each to MIDI bytes with song marks, import the bytes, and compare: every declaration is back with the
same value and the exception checks give the same verdict as before the round trip.

**Acceptance Scenarios**:

1. **Given** a song declaring tensions "2,9", **When** it goes through song.mid with song marks and back, **Then** the re-imported
   song declares the same tensions and its chord-tone duration share is the same as before (1.0 for the planned ninths).
2. **Given** a song declaring swing 0.666667, **When** it goes through the round trip, **Then** the swing declaration is back and
   the swing-aware rhythm metrics equal the straight-eighths reference within the library tolerance.
3. **Given** a song declaring style "electronic", **When** it goes through the round trip, **Then** the style is back with the
   same text, and the MG-288 power-riff verdict (which takes the style as a parameter) is unchanged.
4. **Given** a song with no declarations, **When** it goes through the round trip, **Then** no declaration appears.
5. **Given** an export without song marks, **When** the file is imported, **Then** no declaration is written or read (marks stay
   opt-in, as for chords and roles).

### Edge Cases

- A declaration mark with an unknown name or a value that is too long or has control characters is ignored with a warning, never
  applied.
- A file from another program without marks imports exactly as before.
- The same declaration twice in one file: the first one is kept.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An export with song marks MUST write each present declaration of the three kinds (tensions, swing, style) as one
  text event "mg:declare <name> <value>" in the first track at tick 0.
- **FR-002**: An import MUST read each valid declaration mark back into the song's declarations with the same text value.
- **FR-003**: Only the three named declarations are carried; any other mark name, an empty value, a value over 64 characters
  or a value with control characters is left out with the import warning `import.declaration_text_ignored`; a repeated name
  keeps the first value.
- **FR-004**: Without song marks, and for songs without declarations, the exported bytes MUST be unchanged.
- **FR-005**: CTest `backlog.r8_148.ac01` MUST show, for the library's declared-exception songs, the same declarations and the
  same exception verdicts after the round trip, and MUST reject the MG-288 state: the same round trip with the declaration
  marks removed from the file must make the planned-ninths and swing checks fail, and the test reports that as caught.

### Key Entities

- **Declaration**: name (tensions | swing | style) and text value, kept in the song.
- **Declaration mark**: the marked text event that carries one declaration in a MIDI file.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 declaration kinds come back with identical values.
- **SC-002**: The 3 MG-288 exception checks (tensions.planned_ninths and swing.declared_reads_straight, which rest on
  declarations, and style.power_riff_parallels) give the same verdict (PASS) before and after the round trip.
- **SC-003**: 0 byte changes in exports without song marks or without declarations.
- **SC-004**: The planted MG-288-state round trip is rejected (1 of 1).

## Assumptions

- Song marks (MG-1527, MG-1532) are the opt-in channel for song data in MIDI files; declarations join chords and roles there.
- The declarations are the existing song metadata keys the metrics read; their meaning is unchanged.
- Stored songs and seeded output are unchanged (marks are written only on request and only when a declaration exists).
