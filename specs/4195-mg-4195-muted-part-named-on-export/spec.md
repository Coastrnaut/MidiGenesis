# Feature Specification: The export says when a muted part is written

**Feature Branch**: `fix/export-key-muted`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4195 (no dependency; docs/lab/engineering/backlog/plan.md, research RP-318). Scope: "a muted part is
exported with sound and without a remark." Acceptance: "AC-1: export and midi-export name each muted part and whether it
is in the file [planted: silent] | AC-2: the bytes stay as today unless the person asks to leave muted parts out".

Fault confirmed by reading the code at f3f04ea67e: without `--exclude-muted`, `midigenesis export` (src/cli/main.cpp
exportOne) and `midigenesis midi-export` (cmdMidiExport) write every muted part into the MIDI files, where it plays, and
print nothing about it. With `--exclude-muted` the bundle lists the left-out parts only in export_report.json
(`muted_track` items, src/export/package.cpp:1355) and midi-export only counts them (`excluded=N`) and marks them in
stems.json; neither names them in its output.

## Clarifications

### Session 2026-12-23

Autonomous run: each question was answered with the recommended default (lead standing rule), recorded here.

- Q: Where are the parts named: printed output, a file in the export, or both? → A: Printed output only (standard
  output, beside the other export remarks), so no written file changes (AC-2).
- Q: Does a muted part without notes get a line? → A: Yes, every muted part is named, "with no notes" (FR-002).
- Q: Does `midi-export --preview` name them? → A: No; it writes no file, so it has no file to describe (Edge Cases).
- Q: Which number does a part get? → A: Its 1-based place in the song's track list, the number the person sees in the
  studio, also when parts before it are left out (FR-001).
- Q: Is a muted part's line also printed for the studio's export commands? → A: No; AC-1 names `export` and `midi-export`
  only (Assumptions).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A muted part that is written is named (Priority: P1)

A person mutes a pad while working and exports the song. The output says that the pad is muted in the song but is in the
MIDI files with its notes, so it plays there, and that `--exclude-muted` leaves it out.

**Why this priority**: the reported fault; the person hears a part in the DAW that was silent in the studio.

**Independent Test**: export a song with a muted part without the option and read the output.

**Acceptance Scenarios**:

1. **Given** a song whose part 2 "Pad" is muted and has 1 note, **When** it is exported with `export` or `midi-export`,
   **Then** the output has the line `muted_part: track 2 'Pad' is muted in the song but is in the MIDI files with its 1
   note, so it plays there (--exclude-muted leaves it out)`.
2. **Given** a muted part with no notes, **When** it is exported, **Then** the line says "with no notes" and leaves out
   ", so it plays there".
3. **Given** a song without muted parts, **When** it is exported, **Then** there is no `muted_part:` line.
4. **Given** a copy of the command that prints nothing for muted parts, **When** the same check runs, **Then** it fails
   (planted fault "silent").

### User Story 2 - A muted part that is left out is named (Priority: P1)

The person exports again with `--exclude-muted`. The output names each muted part as left out of the MIDI files.

**Why this priority**: AC-1 asks "whether it is in the file" in both cases.

**Independent Test**: the same song with `--exclude-muted`.

**Acceptance Scenarios**:

1. **Given** the same song, **When** it is exported with `--exclude-muted`, **Then** the output has `muted_part: track 2
   'Pad' is muted in the song and is left out of the MIDI files (1 note)`.

### User Story 3 - The files do not change (Priority: P1)

The written files are the same as before; only the printed output gains lines.

**Independent Test**: compare the written MIDI files of a muted song with those of the same song unmuted.

**Acceptance Scenarios**:

1. **Given** a song with a muted part, **When** it is exported without the option, **Then** every written MIDI file is
   byte for byte the file of the same song with no part muted.
2. **Given** `--exclude-muted`, **Then** the muted parts are left out as today.

### Edge Cases

- Several muted parts: one line each, in the song's track order.
- Every part with music muted and `--exclude-muted`: refused as today (bundle.all_muted, production.empty), nothing new.
- A .mid input to midi-export has no muted flag, so no line.
- `midi-export --preview` writes nothing and prints no `muted_part:` line.
- `batch` exports each generated song through the same bundle step, so it prints the lines of a song with muted parts
  after that song's bundle line (generated songs have none muted).
- `export SONG --out OUT.mid` (the short form, lead 2026-12-23 after the independent reading) always writes muted parts
  and refuses `--exclude-muted` (exit 2), so its lines say the part is in the file and give no hint to the option.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `export` (the bundle with `--dir`, and `export SONG --out OUT.mid`) and `midi-export` MUST print one
  `muted_part:` line for each muted part of the song, in track order,
  with its 1-based track number and its name (the role name when it has none).
- **FR-002**: The line MUST say whether the part is in the MIDI files: "is in the MIDI files with its N notes, so it
  plays there (--exclude-muted leaves it out)" without the option, "is left out of the MIDI files (N notes)" with it.
  N is the part's note count ("1 note", "N notes", "no notes"); a part with no notes leaves out ", so it plays there".
  `export SONG --out` leaves out " (--exclude-muted leaves it out)", because it refuses that option.
- **FR-003**: The written files MUST stay byte for byte as today, with and without `--exclude-muted`: no writer
  changes. Without the option this is measured (SC-002); with it, it rests on the unchanged writer and the existing
  `--exclude-muted` tests.
- **FR-004**: A song without muted parts MUST print no `muted_part:` line; every other output line stays as it is.

### Key Entities

- **Muted part**: a track whose mute flag is set in the song (the studio's Mute). Solo is not read: the export and
  `--exclude-muted` look only at the mute flag today, and this id keeps that.
- **Muted part line**: `muted_part: track <n> '<name>' is muted in the song and ...`, printed on standard output.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a song with two muted parts (one with notes, one without), each command prints exactly two
  `muted_part:` lines, with and without the option, with the wording of FR-002.
- **SC-002**: The written MIDI files without the option equal those of the same song with no part muted (0 differing
  bytes).
- **SC-003**: The check of SC-001 fails on the output of the command before this change (planted fault "silent").
- **SC-004**: `export SONG --out OUT.mid` of the same song prints the two lines without the hint, just before its `wrote`
  line, and OUT.mid equals the one of the song with nothing muted.

## Assumptions

- Output means the command's printed text (standard output), the place where the other export remarks are printed.
- The studio's own export paths (studio export, guided export, the export window) are not named by AC-1 and are left as
  they are; research.md R4 lists them and the other silent MIDI writers for the lead, who may give them an id.
- No MGL, schema or file format changes.
