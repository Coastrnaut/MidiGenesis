# Feature Specification: Exported MIDI keeps locked parts, survives a damaged newest version and ends bends at centre (MG-2112)

**Feature Branch**: `feat/w1-g021-export`
**Created**: 2026-12-18
**Status**: Draft
**Input**: MG-2112 AC-1..AC-3 (source CAP-0497): a locked track is exported unchanged or the export is refused naming
the track; an older verified version still exports unchanged when the newest version is damaged; a pitch bend lane ends
at centre in the exported song file.

## Clarifications

### Session 2026-12-18

- Q: Which exit code does `midi-export` give for a locked-track refusal? → A: 5, the code of its other content refusals
  (3 stays for folder and I/O errors).
- Q: Where exactly does the centre bend go? → A: At the later of the track's last note end and its last bend tick; at an
  equal tick it follows the last bend.
- Q: Is the centre bend added only for the song file, or also for stems and clip files? → A: To the export-time copy of
  the song, so the song file, every stem and clip file carry it.
- Q: How is "an older verified version" chosen in the test? → A: The second newest version on the main line, read by
  its id from a damaged copy of the stored song; its MIDI is written by the same writer as the studio's song MIDI.
- Q: Does a writer change on a locked track count when it only moves the later note of a unison double? → A: Yes: any
  rewrite whose earlier or later note is locked, or that is on a locked track, refuses.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A locked part reaches the song file unchanged (Priority: P1)

A musician has locked a track (or single notes) because it is final. When the production export (the song file
`<name>.mid` with its stems, from `midigenesis midi-export` or the studio's guided export) would have to change any
locked note to write a valid file, the export is refused and the message names the track, so the musician decides
what to change. Otherwise every locked note is in the song file exactly as in the song.

**Why this priority**: a lock is a promise that nothing changes the part; a silent change in the delivered file breaks it.

**Independent Test**: `backlog.cap_0497.ac01_export_locked_track_unchanged_refuse` exports a song with a locked track
and checks the track's note events in the song file with the independent MIDI reader; a second song whose locked track
has two overlapping notes of the same key is refused with the track named and nothing written.

**Acceptance Scenarios**:

1. **Given** a song whose locked track the writer can write as it is, **When** it is exported, **Then** every note of
   that track appears in the song file with the same start, end, key and velocity.
2. **Given** a song whose locked track has two overlapping notes of the same key, **When** it is exported, **Then** the
   export is refused with code `production.locked_track` (exit 5), the message names the track by number and name and the tick
   of the change, and no folder is written.
3. **Given** the same overlap on an unlocked track, **When** it is exported, **Then** the export succeeds and the rewrite
   is reported as before.

### User Story 2 - An older version still exports when the newest is damaged (Priority: P1)

A song is stored with its version history. When the stored content of the newest version is damaged, the musician can
still export an older version that verifies, and the exported file is exactly the file that version gave before the
damage.

**Why this priority**: damage to one version must not cost the musician the rest of their work.

**Independent Test**: `backlog.cap_0497.ac02_export_older_verified_revision_when_` stores six versions, exports the
second newest, damages the stored content of the newest in a copy, and exports the second newest again from the copy.

**Acceptance Scenarios**:

1. **Given** a stored song whose newest version's content is damaged, **When** the newest version is read, **Then**
   the read fails with a typed error (never wrong music).
2. **Given** the same damaged copy, **When** an older version is exported to MIDI, **Then** its bytes equal the export
   of that version made before the damage.

### User Story 3 - Pitch bend ends at centre (Priority: P2)

When a track's last pitch bend is not at centre, the song file adds a bend back to centre at the end of the track's
last note, so a DAW or player that plays the file (or a later song after it) is not left detuned. The file reads back
in an independent MIDI reader and in the product's own import with the bend at centre at the end.

**Independent Test**: `backlog.cap_0497.ac03_export_pitch_bend_centre_exactly` exports a song whose bend lane ends at
+2048 and checks the last bend of the track in the song file and in its stem is exactly centre (8192 raw, 0 signed).

**Acceptance Scenarios**:

1. **Given** a track whose last bend is +2048, **When** it is exported, **Then** the song file's last bend event of that
   channel is centre, at the end of the track's last note, and the export prints one `midi_bend_centred:` line naming
   the track.
2. **Given** a track whose last bend is already centre, **When** it is exported, **Then** no bend is added and the bytes
   are as before.
3. **Given** the exported file, **When** it is imported by the product, **Then** the track's last bend control is 0.

### Edge Cases

- The last bend comes after the last note: the centre bend goes at the last bend's tick, after it.
- A track with bends and no notes: the centre bend goes at the last bend's tick.
- A locked note on an unlocked track that the writer would change: refused in the same way (the lock is per note).
- Several locked changes: the message names the first one in track order and the count of the further changes on locked tracks or notes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The production export MUST refuse with `production.locked_track` when the MIDI writer would change a note
  of a locked track or a locked note, before anything is written; the message MUST name the track (1-based number and
  name), the key and the tick of the first change.
- **FR-002**: Otherwise the notes of locked tracks MUST be written unchanged (start, end, key, velocity).
- **FR-003**: Reading any stored version MUST either give its exact content or fail with a typed error; an older version
  whose content verifies MUST export to the same MIDI bytes after another version's content is damaged.
- **FR-004**: The production export MUST add a centre bend at the end of a track whose last bend is not centre, in the
  song file and the track's stem, and report it on one `midi_bend_centred:` line per track; tracks already at centre are
  unchanged.
- **FR-005**: The project is never modified by the export.

### Key Entities

- **Locked change**: a writer rewrite (shortened or moved note) that falls on a locked track or locked note.
- **Centre bend**: a pitch bend of value 0 (8192 raw) added at a track's end.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of locked notes in exported songs match the song (start, end, key, velocity), or the export is refused
  with the track named and 0 files written.
- **SC-002**: An older verified version exports byte-identically before and after the newest version is damaged.
- **SC-003**: 100% of exported tracks with bend end at centre in the song file and stem; files without bends or already
  at centre are byte-identical to before.

## Assumptions

- Scope: the production export (song file and stems). The bundle export and the studio's single-file exports keep their
  behaviour; extending these rules to them is later work.
- "Imports in a real destination" is tested with the independent MIDI reader and the product's import; no DAW runs in
  the build.
- AC-2 uses the existing version store and its typed read errors; the test damages a copy, never the original.
