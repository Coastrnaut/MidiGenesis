# Feature Specification: The studio shows the CLI's rewrite lines, and the export report reads tracks back from the written file (MG-1534)

**Feature Branch**: `feat/spec-ahead-9`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1534 (source CAP-0179, actor musician, artifact exported MIDI or package; part 2 of 2, part 1 is MG-1533).
AC-1 and AC-4: merged into CAP-0178 AC-4 (MG-1533), no separate acceptance. AC-2: the studio shows the same rewrite lines the
CLI prints for the same export (test `backlog.cap_0179.ac02_studio_rewrites_equal_cli`; fail: the studio shows fewer or
different lines than the CLI). AC-3: the export report lists every written track with the program and tempo read back from the
written file, not from the song (test `backlog.cap_0179.ac03_report_reads_back_written_file`; fail: the report copies program
and tempo from the song, so a writer bug is hidden). Exported MIDI bytes stay unchanged.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (autonomous spec-ahead run, no owner question).

- Q: Is `writtenTracks` always written, or only behind an option? → A: Always, in every bundle's `export_report.json`; the report
  is regenerated per export and no stored project or song changes. The MIDI files keep their bytes.
- Q: Which written files are read back? → A: Every MIDI file the bundle writes: `full_composition.mid` and each `tracks/*.mid`,
  in written order; the score and audio files are not MIDI and are not listed.
- Q: Where does the studio show the rewrite lines? → A: In the export's status tool tip (the MG-1533 export report view), after
  the existing lines; the status text gains one count `; N rewrite line(s)` only when N > 0, so a clean export's message is
  unchanged.
- Q: Which program is listed when a track has several program changes? → A: The first one in the track, plus the count of
  program changes, so a later change is visible without listing all of them.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The studio tells me the same rewrites as the command line (Priority: P1)

A musician exports a song with overlapping same-pitch notes from the studio's "Export MIDI file" and "Export production MIDI"
commands. The command line prints one `midi_rewritten:` line per note the writer shortened and one `midi_key_approximated:` line
per key it approximated. Today the studio's planned MIDI export and production MIDI export show only a one-line success message,
so the musician learns of the rewrites only by running the CLI.

**Why this priority**: a silent rewrite in the studio is a hidden change to the musician's notes.

**Independent Test**: export the same planted song (two overlapping notes of one key, one mode key) through the CLI command and
through the studio command; the studio's report lines equal the CLI's stderr report lines, line for line and in order.

**Acceptance Scenarios**:

1. **Given** a song whose track 1 has two overlapping notes of key 60, **When** it is exported with the studio's "Export MIDI
   file", **Then** the studio's export report holds exactly the lines `midigenesis export-planned` prints to stderr for the same
   song and file name.
2. **Given** the same song, **When** it is exported as production MIDI from the studio, **Then** the studio's report holds
   exactly the lines `midigenesis midi-export` prints to stderr for the same song.
3. **Given** a song with no rewrites, **When** it is exported, **Then** the studio shows no rewrite lines and the success message
   is unchanged.

### User Story 2 - The export report reads the written file (Priority: P1)

A musician opens the bundle's `export_report.json` to check what was written. Each written MIDI file's tracks are listed with the
program and tempo found in that file's own bytes, so a writer bug that drops a program change or writes the wrong tempo shows up
as a difference from the song.

**Why this priority**: a report that copies values from the song cannot reveal a writer fault.

**Independent Test**: export a bundle, then plant a writer fault that writes program 0 for every track; the report lists program 0
for those tracks while the song says otherwise, and a test that compares the report with the song fails.

**Acceptance Scenarios**:

1. **Given** a three-track song (programs 33, 0 and a drum track), **When** it is exported as a bundle, **Then**
   `export_report.json` lists every track of `full_composition.mid` and of each per-track file, each with its 1-based index,
   name, channel, program read from the file (or none when the file has no program change) and the first tempo in beats per
   minute read from the file.
2. **Given** the planted writer fault `export-readback-program-zero` that writes program 0, **When** the bundle is exported,
   **Then** the listed programs are 0 (what the file holds), not the song's programs.
3. **Given** a song with a tempo change in bar 5, **When** it is exported, **Then** each file's entry lists the first tempo and
   the count of tempo events read from the file.

### Edge Cases

- A written file that cannot be read back: the report holds a `readback_error` entry for that file and the export still succeeds
  (the report never invents values).
- A track with no program change (drums, or production MIDI with no program changes): `program` is null, never the song's value.
- A file with no tempo event: tempo is null and the report names the default of 120 beats per minute that readers assume.
- A track with no notes is still listed.
- Exports with no rewrites keep their current studio messages.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio's planned MIDI export MUST show, in its export report view (status tool tip) after the existing lines, the exact report lines the CLI's planned
  export prints to stderr for each written file, in file order.
- **FR-002**: The studio's production MIDI export MUST show the exact report lines `midigenesis midi-export` prints for the same
  song file.
- **FR-003**: The lines MUST come from one shared formatter used by both the CLI and the studio, so they cannot drift.
- **FR-004**: The bundle's `export_report.json` MUST gain a `writtenTracks` list with one entry per written MIDI file (target
  name) and, inside it, one entry per track read back from that file's bytes: index, name, channel, first program (or null), program change count, note count.
- **FR-005**: Each file entry MUST hold the first tempo (beats per minute, or null) and the number of tempo events, read back from
  the written bytes.
- **FR-006**: The read-back MUST use the written bytes only; no value in `writtenTracks` may be taken from the song.
- **FR-007**: A file that cannot be read back MUST be listed with a `readback_error` text instead of tracks; the export does not
  fail for it.
- **FR-008**: Exported MIDI files, per-track files, `stems.json`, score and audio MUST keep their bytes; only `export_report.json`
  gains the new list.
- **FR-009**: The test-only planted fault `export-readback-program-zero` MUST be a test-only export option that no command
  line flag exposes, and product output MUST never change while it is unset.

### Key Entities

- **Written track entry**: index, name, channel, first program or null, program change count, note count; read from one file.
- **Written file entry**: target name, first tempo or null, tempo event count, tracks or readback error.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the planted song, the studio's report lines equal the CLI's lines in 100% of positions (same count, same text).
- **SC-002**: With the planted writer fault, at least one listed program differs from the song, so the fault is visible in the
  report in 1 of 1 runs.
- **SC-003**: All existing MIDI goldens keep their sha256 (0 changed).

## Assumptions

- "The export report" is the bundle's `export_report.json` (MG-648); production MIDI's `stems.json` keeps its bytes because
  stored manifests replay unchanged.
- The studio's export report view is the status text and tool tip the MG-1533 view already uses.
- The studio window wiring (src/gui) belongs to the studio window slot; see Notes.

## Notes

- Proposed split: **MG-1534a** (core and CLI: the shared formatter, the read-back list, the planted fault; about 2 h) and
  **MG-1534b** (studio window slot: showing the lines in the two studio export commands; about 1 h). The GUI part is a split for
  the studio window slot.
