# Feature Specification: MG-2742 import warnings reach every legacy command, a missing End Of Track is tolerated on workspace import, and assumed defaults are named

**Feature Branch**: `feat/r7-g092-export`

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2742 extends the passed MG-879 (rule 8; source R8-469, units P-E-0035, P-E-0039,
R-IDEA-23002). AC-1: warn about dropped MIDI events in the legacy commands (render output). AC-2: import a MIDI file whose
track lacks End Of Track (workspace import output). AC-3: scraped and performed MIDI files often carry no tempo, meter or
key; on import, report which were absent so defaults were assumed (120 qpm, 4/4, no key). Tests backlog.r8_469.ac01..ac03.
Warnings only: notes and replay stay unchanged."

## Clarifications

### Session 2026-12-22

- Q: What exact text does the assumed-defaults warning have? → A: `import.defaults_assumed: the file sets no <list> at tick 0; the import assumed <values>`, where the list is in the fixed order tempo, time signature, key signature, joined by ", " and " and ", and the values are `120 qpm`, `4/4` and `no key` in the same order (text output prints it after `warning: `, `--json` carries the same string).
- Q: Which inputs of the legacy commands print the new warning lines? → A: only MIDI files; project, song text and score inputs have no SMF import report and print as before.
- Q: What do the track and tick of `import.missing_eot` say? → A: the 0-based file track becomes the 1-based track in the message `track <N> has no End Of Track; its chunk was read to its end at tick <T>`, T the last event tick of the track; the aggregated workspace line is `import.missing_eot xK`.
- Q: Does a track without End Of Track change the dangling-note handling? → A: no; notes still sounding at the end of the chunk are closed and counted exactly as in a track with End Of Track at that tick.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Legacy commands say what the import dropped (Priority: P1)

A musician renders or analyzes a MIDI file with `midigenesis render`, `midigenesis analyze` or another command that reads
a song file. The file holds events the song cannot keep (lyrics, markers it cannot place, SysEx) or implausible values.

**Why this priority**: today only `midigenesis validate` prints the import warnings; render and analyze drop such events
silently, so the musician cannot tell the output is missing something from the file.

**Independent Test**: `backlog.r8_469.ac01`.

**Acceptance Scenarios**:

1. **Given** a MIDI file with a lyric event, **When** `midigenesis render` reads it, **Then** standard error has one line
   `warning [import.meta_unsupported] <message>` and the rendered output file is the same as before this feature.
2. **Given** a MIDI file with an implausible tempo (MG-879 fixture `tempo_1us.mid`), **When** `midigenesis analyze` reads
   it, **Then** standard error has the MG-879 line `warning import.tempo_out_of_range at track 1 tick 0: value ...`.
3. **Given** a clean generated song, **When** render or analyze reads it, **Then** no `warning` line appears and standard
   output is byte-identical to before.

---

### User Story 2 - A track without End Of Track still imports into the workspace (Priority: P2)

A musician imports into a workspace (`midigenesis_ws import`) a MIDI file written by a tool that left out the End Of
Track mark, while every track chunk is otherwise complete.

**Why this priority**: today the import refuses the whole file (`midi.missing_eot`) although its notes are all readable.

**Independent Test**: `backlog.r8_469.ac02`.

**Acceptance Scenarios**:

1. **Given** a format 1 file whose note track has 3 notes and no End Of Track, chunk length right, **When** it is
   imported with `midigenesis_ws import`, **Then** the import succeeds with 3 notes and prints the warning
   `import.missing_eot x1` (text) and the same string in the `--json` warnings.
2. **Given** the same file, **When** `midigenesis validate` or any other reader reads it, **Then** it is refused with
   `midi.missing_eot` exactly as before (the export.smf_contract refusal list is unchanged).
3. **Given** a file whose chunk is cut inside an event (truncated), **When** it is imported, **Then** it is refused as
   before; only a fully read chunk is tolerated.

---

### User Story 3 - The import names the defaults it assumed (Priority: P3)

A musician imports a scraped or performed MIDI file that has no tempo, no time signature or no key signature at its start.

**Why this priority**: the imported song then shows 120 qpm, 4/4 and no key, and the musician cannot tell these came from
the defaults rather than from the file.

**Independent Test**: `backlog.r8_469.ac03`.

**Acceptance Scenarios**:

1. **Given** a file with notes and no tempo, meter or key event at tick 0, **When** it is imported with
   `midigenesis_ws import`, **Then** exactly one warning `import.defaults_assumed: ...` names all three (tempo 120 qpm,
   time signature 4/4, no key).
2. **Given** a file with a tempo and a time signature at tick 0 but no key signature, **When** it is imported, **Then** the
   one warning names only the key.
3. **Given** a file with all three at tick 0, **When** it is imported, **Then** no `import.defaults_assumed` appears.

### Edge Cases

- A file whose first tempo is at a later tick still had no tempo at tick 0: the default was assumed until that tick, so it
  is named.
- Several tracks without End Of Track give one warning per track, counted in the aggregated `xN` line.
- A file that lacks End Of Track and also has implausible values gives both warnings; neither replaces the other.
- `--lenient` imports keep their own loss report (`midi.track_end_missing`) and are not changed.
- Warnings never change the imported notes, the song, exported MIDI bytes or the replay of stored songs.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every legacy `midigenesis` command that reads a song file through the shared song loader MUST print each
  import warning of a MIDI file on standard error, one line each: the MG-879 form for the plausibility codes
  (`warning <code> at track <N> tick <T>: value <V>; <message>`) and `warning [<code>] <message>` for the others; the open
  notes keep their existing `note:` lines.
- **FR-002**: Standard output and every written file of those commands MUST stay byte-identical to before.
- **FR-003**: `midigenesis_ws import` MUST accept a MIDI track chunk that is read to its declared end without an error and
  without End Of Track, keep every event of it, and report `import.missing_eot` once per such track (track and last tick).
- **FR-004**: Every other reader MUST keep refusing such a file with `midi.missing_eot`.
- **FR-005**: `midigenesis_ws import` MUST report one note `import.defaults_assumed` when the file has no tempo, no time
  signature or no key signature at tick 0, naming exactly the absent ones and the value assumed for each (120 qpm, 4/4, no
  key); a file with all three at tick 0 gets none.
- **FR-006**: The imported song MUST be the same with or without these warnings (same notes, tempo map, meters, key).
- **FR-007**: The codes MUST be documented in docs/cli/README.md beside the MG-879 codes.

### Key Entities

- **Import warning**: code, message, track (or none), tick, value (MG-879).
- **Assumed default**: one of tempo (120 qpm), time signature (4/4), key signature (no key), absent at tick 0.

## Success Criteria *(mandatory)*

- **SC-001**: For 1 planted lyric file and the MG-879 tempo fixture, render and analyze print exactly 1 matching warning
  line each on standard error; their standard output and written files equal those of the same commands with the warning
  printing removed (0 byte differences on a clean song).
- **SC-002**: 1 planted file without End Of Track imports with 3 notes and 1 `import.missing_eot` in text and `--json`;
  `midigenesis validate` refuses it with `midi.missing_eot`; the export.smf_contract refusal list is unchanged.
- **SC-003**: 3 planted files (none, two of three, all three present) give 1, 1 and 0 `import.defaults_assumed` warnings
  naming 3, 1 and 0 defaults.
- **SC-004**: Each of the 3 tests fails when its warning is removed (planted fault: MG-879 behaviour restored).

## Assumptions

- "Legacy commands" are the `midigenesis` commands that open a song through the shared loader (`render`, `analyze` and
  the other commands using it); `validate` already prints the warnings and is unchanged.
- Tolerating a missing End Of Track is limited to the workspace import, the person's own import route, so every scoring,
  check and analysis reader keeps its strict refusal (reversible lead decision).
- "Look like presets" (a 120 qpm and 4/4 written by a DAW template) cannot be told apart from a deliberate choice and is
  not reported; only absent events are named.
- The studio window's MIDI import is outside this feature (another slot owns that file); it can turn on the same option
  later.
- Offline only; no provider, no spend; the core stays Qt-free.
