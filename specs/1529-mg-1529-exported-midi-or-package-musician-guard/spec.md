# Feature Specification: A safe export: muted tracks, notation, changed target

**Feature Branch**: `feat/b1000-export-2`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1529: AC-1: `export` of the whole song leaves out muted tracks with the exclude-muted option. AC-2: before the MusicXML export a notation check lists bad enharmonic spellings, overfull bars and broken ties with bar and track. AC-3: if the export target changes after the preview was confirmed, the export stops and asks again.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Which files of the package leave muted tracks out? → A: All that are listened to or read as notes: MIDI files, variations and score. `composition.json` stays the whole song, so nothing is lost.
- Q: Does a notation finding stop the export? → A: No. It is listed; the person decides.
- Q: Which spelling is bad? → A: A note that belongs to the key but stands on another note's line, such as F for E# in F# major. Notes outside the key are not judged.
- Q: What counts as a changed target? → A: A planned file that appeared, disappeared, or has another size or time than when the list was shown.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Muted tracks stay out (Priority: P1)

A musician mutes two sketches and exports with `--exclude-muted`; no file plays them.

**Why this priority**: today they must be deleted by hand in the DAW.

**Independent Test**: export with one muted track and read all files.

**Acceptance Scenarios**:

1. **Given** a song with a muted track, **When** it is exported with the option, **Then** neither the song file, the track files nor the score hold its notes, and the report names it.
2. **Given** no option, **When** it is exported, **Then** the files are the same as before.
3. **Given** every track is muted, **When** it is exported with the option, **Then** the export is refused and writes nothing.

### User Story 2 - The score is checked (Priority: P2)

A musician exports a score and reads at once which bars a player would stumble over.

**Why this priority**: a wrong bar is found at the rehearsal otherwise.

**Independent Test**: check a score with one planted mistake of each kind.

**Acceptance Scenarios**:

1. **Given** a score with a wrong spelling, a bar that is too long and a tie that leads nowhere, **When** it is checked, **Then** each is listed with its kind, bar and track.
2. **Given** a clean score, **When** it is checked, **Then** nothing is listed.

### User Story 3 - Nothing new is overwritten (Priority: P1)

A musician looks at the list of files and presses Export. A file was added to the folder meanwhile. The export stops and shows the new list.

**Why this priority**: otherwise the new file is lost under an old agreement.

**Independent Test**: change the folder between list and export.

**Acceptance Scenarios**:

1. **Given** a list that was shown, **When** a planned file appears, disappears or changes before Export is pressed, or while the question about replacing is open, **Then** nothing is written, the list is renewed and the person is asked to look again.

### Edge Cases

- The same spelling occurs many times in a bar: it is one line with the number of notes.
- A drum part has no spelling.
- Many findings: `export` prints 20 and the number of the rest, `export.musicxml` 100 and the number of the rest. `score-check --json` lists all.
- A changed file outside the list does not stop the export.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `export` and `studio export` MUST take `--exclude-muted` for MIDI, score and package.
- **FR-002**: Every left-out track with music MUST be listed in the package's report, and by `studio export` also in its result, for every format.
- **FR-003**: An export of which nothing would remain MUST be refused before anything is written, also before a missing destination folder is made.
- **FR-004**: A notation check MUST list spelling, overfull bar and broken tie with kind, bar and track. Every command that exports a score (`export`, `studio export`, the studio window, the MCP tool `export.musicxml`) MUST show its result. When the written score cannot be read back, the check MUST say that instead of listing nothing.
- **FR-005**: The guided export MUST stop before writing when a planned file differs from the list that was shown, and MUST show the new list.
- **FR-006**: Without the option, exported bytes MUST NOT change.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 notes of muted tracks are in the files written with the option.
- **SC-002**: All 3 planted mistakes are listed, and 0 in the clean score.
- **SC-003**: 0 bytes are written when the target changed.

## Assumptions

- The notation check reads the written score, so it sees what a notation program would see.
