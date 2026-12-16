# Feature Specification: Canonical MIDI and the MG Chart parity tool

**Feature Branch**: `feat/mg-3570-3574-chart-parity`

**Created**: 2026-12-14

**Status**: Draft

**Input**: User description: "MG-3572 Canonical MIDI and the MG Chart parity tool. An independent Standard MIDI decoder (separate from the chart writer) with a canonical hash covering PPQ, ordered tracks including empty lanes, track names, channels, same-tick order, onsets and offs, pitch, velocity, programs, CC, bends, tempo, metre and markers; raw file byte equality reported separately. A command `studio chart parity <manifest>` compiles each song's effective MG Chart source (never reading the reference MIDI to build), decodes the rebuilt and the delivered files, and writes a per-song TSV. Offline, no AI call."

## Context

MG-3570 and MG-3571 rebuild an MG Chart song into MIDI the way the album pipeline's builders did. This feature proves
it, song by song. A decoder that shares no code with the chart writer reads any Standard MIDI file into a canonical
listing of what a listener and a sequencer can tell apart (timing resolution, tracks in order, names, channels, every
note's start, end, pitch and loudness, programs, controllers, bends, tempo, metre and markers, in the order they occur
at each tick). The hash of that listing is the canonical hash. A command reads a manifest of songs, rebuilds each from
its effective MG Chart source, and writes one row per song with the hashes, the verdict and, for a mismatch, the first
place the two files differ. The delivered MIDI is only decoded for comparison; the build never reads it.

## Clarifications

### Session 2026-12-14

- Q: How does the command signal a mismatch: by its exit code or in its result? → A: In its result, as the studio's other checks do: exit 0 with outcome `match` (every row matched) or `mismatch`; exit 3 when the manifest cannot be read, 4 when it is malformed, 7 for a holdout path or an existing output without `--overwrite`, 2 for usage errors.
- Q: What happens when `--out` is not given? → A: Refused as a usage error (exit 2) before any song runs; the table is always a file.
- Q: What happens when the output file already exists? → A: Refused (exit 7) unless `--overwrite` is given, so an earlier run's table is never replaced by accident.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Compare a rebuilt song with its delivered file (Priority: P1)

An engineer has a song's effective MG Chart source and its delivered MIDI file. They want one verdict: does the
rebuild match, and if not, where is the first difference.

**Why this priority**: It is the proof the owner asked for; without it nothing shows the chart format reproduces the corpus.

**Independent Test**: Rebuild the industrial 035 fixture and compare its canonical hash with the canonical hash of the
same bytes decoded again: equal; change one note's loudness in a copy: the first difference names that track, event and tick.

**Acceptance Scenarios**:

1. **Given** a rebuilt file and a delivered file with the same bytes, **When** they are compared, **Then** the canonical hashes are equal, raw byte equality is yes and the verdict is match.
2. **Given** two files that differ only in how events are encoded (running status, a note-on with loudness 0 instead of a note-off, a different end-of-track position), **When** they are compared, **Then** the canonical hashes are equal, raw byte equality is no and the verdict is match.
3. **Given** two files that differ in one note's loudness, **When** they are compared, **Then** the verdict is mismatch and the first difference names the track number, the event number in that track, its tick and both values.

---

### User Story 2 - Run the parity of a whole corpus from a manifest (Priority: P1)

An engineer passes a manifest listing each song's three files (raw reply, effective source, delivered MIDI) and gets
a table with one row per song and a summary of totals.

**Why this priority**: MG-3574 runs it over the 400 songs; the manifest stays outside the repository.

**Independent Test**: A manifest of two fixture rows (sources from tests/fixtures/chart, delivered files written from
the rebuild to a temporary folder) gives two rows with match yes and totals 2 matched, 0 mismatched, 0 failed.

**Acceptance Scenarios**:

1. **Given** a manifest with N rows, **When** `studio chart parity <manifest> --out <table>` runs, **Then** the table has a header and N rows in manifest order with: song id, dialect, raw-reply hash, effective-source hash, delivered-MIDI hash, rebuilt canonical hash, delivered canonical hash, raw byte equality, match, first difference and cause.
2. **Given** a row whose effective source does not build (a reader or builder stop), **When** the command runs, **Then** that row's match is no, its cause names the diagnostic code, and later rows still run.
3. **Given** a row whose file is missing, **When** the command runs, **Then** that row's match is no with cause `missing_file` naming the column, and the run continues.
4. **Given** a run finishes, **When** the result is printed, **Then** it gives the totals (rows, matched, mismatched, failed) and the outcome `match` only when there is at least one row and every row matched, `mismatch` otherwise (an empty manifest proves nothing).

---

### Edge Cases

- A delivered file that is not a valid Standard MIDI file: cause `delivered_unreadable` with the decoder's reason.
- A file with more or fewer tracks than the other: the first difference names the first missing track.
- A track with no events besides its name (an empty lane) counts as a track and is compared.
- Tempo, metre and marker events in a track other than the first are kept in their own track.
- A manifest line with the wrong number of columns, a header missing a required column, or a dialect other than `industrial` or `funk`: refused (exit 4) with its line number before any song runs.
- A manifest or output path naming a holdout folder is refused before any read.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The decoder MUST read Standard MIDI files of format 0 and 1 with any timing resolution in ticks per quarter, accepting running status, note-on with loudness 0 as a note end, and any delta encoding.
- **FR-002**: The canonical listing MUST contain the format, the ticks per quarter, and for each track in file order: its name (the first track-name event at tick 0, or empty), and every musical event in file order with its absolute tick: note start (channel, pitch, loudness), note end (channel, pitch), program change, controller (channel, number, value), pitch bend (channel, value), channel and key pressure, tempo (microseconds per quarter), metre (numerator, denominator, clocks, thirty-seconds), key signature and marker text.
- **FR-003**: The canonical listing MUST leave out what does not change the music: how events are encoded, text, copyright, lyric and instrument-name events, sequencer-specific and system-exclusive data, and the end-of-track position; the leaving-out list is part of the canonical rules `mid-canon/1`.
- **FR-004**: The canonical hash MUST be the SHA-256 of the canonical listing's text, with the rules name in its first line.
- **FR-005**: Raw byte equality MUST be reported separately from the canonical comparison.
- **FR-006**: The comparison MUST report the first difference: the track number, the event number within the track, the tick and the two canonical lines (or `missing` when one side has no such track or event), or a header difference.
- **FR-007**: The decoder MUST share no code with the MG Chart writer, and the rebuild MUST NOT read the delivered file.
- **FR-008**: `studio chart parity <manifest>` MUST read a tab-separated manifest with a header and the columns `id`, `dialect`, `raw_reply`, `effective_source`, `delivered_midi` (paths absolute or relative to the manifest's folder), and an optional `build_date` column for the funk credit date.
- **FR-009**: The command MUST write the table named by `--out` with the columns `id`, `dialect`, `raw_reply_sha256`, `effective_source_sha256`, `delivered_midi_sha256`, `rebuilt_canonical_sha256`, `delivered_canonical_sha256`, `raw_bytes_equal`, `match`, `first_difference`, `cause`, one row per manifest row in manifest order.
- **FR-010**: Every non-matching row MUST name a cause from the fixed list `canonical_differs`, `build_stopped:<code>`, `missing_file:<column>`, `delivered_unreadable`, `rebuilt_empty`; a row matches only when the canonical hashes are equal. `rebuilt_empty` means the source built but wrote no file (no notes at all); `delivered_unreadable` means the delivered file is not a Standard MIDI file the decoder accepts.
- **FR-011**: The command MUST report totals (rows, matched, mismatched = rows with `canonical_differs`, failed = rows with any other cause) and the outcome `match` (at least one row, all matched) or `mismatch` with exit 0; an unreadable manifest exits 3, a malformed manifest 4, usage errors (including a missing `--out`) 2.
- **FR-012**: The command MUST refuse (exit 7) any manifest, listed file or output path that names a holdout folder, before reading it, and an existing output file unless `--overwrite` is given.
- **FR-013**: Everything runs offline; no AI or provider call and no network.

### Key Entities

- **Canonical listing**: the rules name, header line, and per-track lines of a decoded file.
- **Manifest row**: one song's id, dialect, three file paths and optional build date.
- **Parity row**: the hashes, equality flags, verdict, first difference and cause of one song.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The two committed fixtures rebuild to files whose canonical hash equals that of the delivered files and whose raw bytes are equal (checked through the delivered SHA-256 in tests/fixtures/chart/expected.tsv).
- **SC-002**: Re-encoding a file (running status, loudness-0 note ends, other end-of-track position) never changes its canonical hash; changing one note's pitch, loudness, start or end always does.
- **SC-003**: For every mismatch the table names a cause and, for `canonical_differs`, a first difference with track, event and tick.
- **SC-004**: A 400-row manifest runs to the end even when individual rows fail, with one table row per manifest row.

## Assumptions

- The manifest is written by hand or by MG-3574 and kept in the private results repository; it is never committed here.
- The raw reply is hashed only in this feature; whether it built on the first pass is MG-3574's column.
- The dialect column is `industrial` or `funk`, the names MG-3570 uses.
- Tests are written and compiled, not run (BUILD-1000); the corpus run is MG-3574's.
- The command's registration in the shared command table is done by the integration lane at merge (BUILD-1000 shared registries rule); this feature supplies the handler and the registration function.
