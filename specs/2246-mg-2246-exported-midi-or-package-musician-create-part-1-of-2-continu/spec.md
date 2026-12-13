# Feature Specification: Chord symbols, no sound changes, and production MIDI from the studio command

**Feature Branch**: `feat/b1000-midi-export`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-2246: AC-1: the MusicXML export writes one chord symbol per chord at the chord's stored beat, with matching root and kind. AC-3: an option writes the production
MIDI without program changes. AC-4: production MIDI and bundle are offered in the guided export and as a `studio export` format. AC-2 and AC-5 were dropped from the
ledger as duplicates.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Are chord symbols on by default? → A: No (confirmed by the lead). Existing scores keep their bytes.
- Q: Why are bank selects left out with the program changes? → A: A bank select only prepares the next program change and could switch the producer's sound later.
- Q: Does `--overwrite` replace a production folder? → A: No. The production export never replaces a folder; the message says to choose another one.
- Q: In which part do the chord symbols stand? → A: In the first part that is not drums, once for the score.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Chord symbols in the score (Priority: P1)

A musician opens the exported score and sees the chords above the staff.

**Why this priority**: players read chord symbols; the song knows them and the score leaves them out.

**Independent Test**: export a song with known chords with the option and read root, kind, bass and position of each symbol.

**Acceptance Scenarios**:

1. **Given** a song with C, Am7, F/A and G7, each on a known beat, **When** the score is exported with `--chord-symbols`, **Then** it holds four chord
   symbols with those roots and kinds, the third with bass A, each on its beat.
2. **Given** a chord that starts in the middle of a held note, **When** the score is exported, **Then** the symbol stands at its own beat.
3. **Given** no option, **When** the score is exported, **Then** it is the same as before, byte for byte.

### User Story 2 - MIDI without sound changes (Priority: P2)

A producer has chosen the sounds in the DAW and exports with `--no-program-changes`; the imported tracks do not switch them.

**Why this priority**: otherwise each program change must be deleted by hand.

**Independent Test**: export and search all files for program changes.

**Acceptance Scenarios**:

1. **Given** a song with programs, bank selects and a program change in the middle, **When** it is exported with the option, **Then** song file, stems and
   clips hold no program change and no bank select, and every note is the same.

### User Story 3 - Production MIDI from the studio command (Priority: P2)

A musician or the AI exports a stored version with `studio export --format production`.

**Why this priority**: until now only the older command and the window could do it.

**Independent Test**: export a version and compare the folder with that of `midi-export`.

**Acceptance Scenarios**:

1. **Given** a song version, **When** it is exported with `--format production`, **Then** the folder `song` holds the same files as `midi-export` writes for
   that song, and the manifest lists each with its hash.
2. **Given** the folder exists, **When** the command runs again, **Then** it is refused, also with `--overwrite`, and nothing changes.
3. **Given** the guided export, **When** the producer ticks "No program changes", **Then** the MIDI files hold none.

### Edge Cases

- A chord whose name is not known to the chord list: the symbol is written with its text and the kind "other"; no chord is left out.
- A chord after the last bar, or of no length: left out of the score and listed in the export report.
- Two chords on one beat: both are written, in song order.
- The song has only drum tracks: the symbols stand in the first part.
- A song without chords: the option changes nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With `--chord-symbols`, the score MUST hold one chord symbol for each chord inside the score, at the chord's stored beat.
- **FR-002**: Root, kind and a different bass note MUST match the chord; a kind that MusicXML cannot name exactly MUST keep the chord's own text.
- **FR-003**: A chord that is left out MUST be listed in the bundle's export report; `studio export --format musicxml`, which has no such report, MUST name it in its notes.
- **FR-004**: The score MUST stay valid against the MusicXML 4.0 schema.
- **FR-005**: `export --chord-symbols` and `studio export --format musicxml|package --chord-symbols` MUST both offer the option; it is off unless asked for.
- **FR-006**: With `--no-program-changes`, no production MIDI file MUST hold a program change or bank select; notes and other events stay.
- **FR-007**: That choice MUST be recorded in `stems.json` and named in the import checklist, only when it is used.
- **FR-008**: The guided export MUST offer the choice; it is off by default.
- **FR-009**: `studio export --format production` MUST write the same folder as `midi-export` for the same song and options, with a manifest.
- **FR-010**: An existing folder MUST never be replaced by `--format production`.
- **FR-011**: Without these options every exported byte MUST stay as it is.
- **FR-012**: The song itself MUST NOT change, and nothing MUST be sent anywhere.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the example, 4 of 4 chord symbols have the right root, kind and beat.
- **SC-002**: 0 program changes and 0 bank selects are found in an export with the option.
- **SC-003**: 100% of the MIDI files of `studio export --format production` equal those of `midi-export`.

## Assumptions

- The guided export already writes the production MIDI files; the bundle stays its own menu command beside it and `studio export --format package` exists.
- Nothing was opened in a DAW or a notation program.
