# Feature Specification: Exports keep what they drop today, part 2 of 2 (MG-2119)

**Feature Branch**: `feat/spec-ahead-9`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-2119 (CAP-0502, actor system, artifact exported MIDI or package). AC-2 was dropped from the ledger (merged with CAP-0503
AC1). The five acceptance criteria that remain:

- AC-1: the MusicXML export keeps every tempo change, key change, duplicate note and duration, or lists each one it drops in the
  export report. Test `backlog.cap_0502.ac01_musicxml_keeps_tempo_key_or_reports`.
- AC-3: the MIDI export writes bank select MSB, then LSB, then the program change, and a round trip keeps that order and the detected
  role. Test `backlog.cap_0502.ac03_bank_select_before_program`.
- AC-4: an interrupted export leaves either the old file or the complete new file, never a partial one. Test
  `backlog.cap_0502.ac04_atomic_export`.
- AC-5: the MIDI export stores the plan fields (chord map, energy curve, tension, motifs and roles), and re-importing the file restores
  all of them. Test `backlog.cap_0502.ac05_plan_fields_round_trip_midi`.
- AC-6: a write fault during a replace, beside a folder with a similar name, leaves the bytes of that folder unchanged. Two section
  names that become the same safe folder name are refused or kept apart. The ledger text is cut off and names no test. The
  provisional name `backlog.cap_0502.ac06_replace_keeps_similar_folder` is for the lead to confirm.

Context found in the code (2026-12-22):

- **AC-1**: the score export already reports tempo and key changes after the last measure (MG-1225 line), and rounded tempos.
- **AC-3**: the current MIDI writer (V3) already writes bank select before the program at tick 0.
- **AC-4**: every export writer saves through the atomic writer, and the studio export has test-only fault switches (MG-1282).
- **AC-5**: opt-in song marks (MG-1527, MG-1532) already carry chords and roles. Section energy, tension and motifs are not carried.
- **AC-6**:
  - bundle replace keeps the old bundle aside and puts it back on failure (MG-1041);
  - section clip folders are numbered apart;
  - a clip list with two names for one folder is refused.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (autonomous spec-ahead run, no owner question).

- Q: Are plan fields written into every MIDI export or only on request? → A: only with song marks on (the existing opt-in
  `--song-marks` / `song_marks`); default MIDI bytes stay unchanged.
- Q: How are plan fields carried in the file? → A: as two new mark kinds beside mg:chord and mg:role: `mg:section {...}` on the first
  track at each section start (label, type, bars, energy, tension when declared) and `mg:motif {...}` at tick 0 (id, degrees,
  durations, provenance); "energy curve" means the per-section energy targets.
- Q: What does the score do with two notes of one pitch starting together on one track? → A: both are written, the second copy in
  its own voice (the MG-1267/MG-1268 layering already does this); the test proves both read back. A copy that cannot be placed is
  listed as `duplicate_note` / `dropped` with its tick and track, never silently.
- Q: Which test name does AC-6 get? → A: provisionally `backlog.cap_0502.ac06_replace_keeps_similar_folder`; the lead confirms or
  renames it at allocation.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The score keeps tempo, keys, doubled notes and lengths (Priority: P1)

**Independent Test**: export a song with three tempo changes, two key changes inside the song, a doubled note and notes tied across bars,
then read the score back. Every item is there, or it is listed in the export report.

**Acceptance Scenarios**:

1. **Given** a song with two key changes inside the song, **When** exported to MusicXML, **Then** both key signatures are in the
   score at their measures; a second change in the same bar is listed in the report, never lost silently.
2. **Given** a tempo change in the middle of a bar, **When** exported, **Then** the score has a metronome mark at that position.
3. **Given** two notes of one pitch starting together on one track, **When** exported, **Then** the score has both (in separate voices), or the
   report lists a `duplicate_note` item.
4. **Given** a note longer than its bar, **When** exported, **Then** its tied parts add up to its length, or the report lists the
   change.

### User Story 2 - Bank and program arrive in order (Priority: P2)

**Independent Test**: export a track with bank MSB 1 and LSB 2 and program 49; read the file back; the events come as CC0, CC32, program,
and the imported role equals the exported one.

**Acceptance Scenarios**:

1. **Given** a track with a bank select, **When** exported, **Then** CC0, then CC32, then the program change come at tick 0 on its
   channel.
2. **Given** that file, **When** imported, **Then** the order is kept on the next export and the track's role is the same.

### User Story 3 - An interrupted export never leaves half a file (Priority: P1)

**Independent Test**: export over an existing file and cut the save at each step. The old bytes stay unless the save completed.

**Acceptance Scenarios**:

1. **Given** an existing song.mid, **When** the export fails at create, write, flush or replace, **Then** song.mid has its old bytes and
   no temporary file is left.
2. **Given** the export process is killed before the replace, **Then** song.mid has its old bytes.

### User Story 4 - The plan comes back from the file (Priority: P2)

**Independent Test**: export with song marks a song with chords, sections carrying energy and tension, two motifs and part roles.
Re-import the file: all five come back equal.

**Acceptance Scenarios**:

1. **Given** song marks are asked for, **When** exported and re-imported, **Then** chords, section energy, section tension, motifs and
   roles are equal to the source.
2. **Given** song marks are not asked for, **When** exported, **Then** the file is byte-identical to today.
3. **Given** a file whose plan mark cannot be read, **When** imported, **Then** the import warns, naming the mark, and keeps the rest.

### User Story 5 - Replacing never touches a neighbour (Priority: P3)

**Independent Test**: beside the bundle "song", keep the folders "song 2", "Song" (where the disk tells the two apart),
"song.previous-x" and "song.partial-x". Fail a replace of "song" at each step. Every neighbour keeps its bytes.

**Acceptance Scenarios**:

1. **Given** a neighbour folder with a similar name, **When** a replace of the bundle fails at any step, **Then** the neighbour's file
   list and bytes are unchanged.
2. **Given** two sections named "Verse/1" and "Verse:1", **When** exported as section clips, **Then** they get two different folders.
   **Given** the same two names in an explicit clip list, **Then** the list is refused as `duplicate name`.

### Edge Cases

- Key changes are bar-based, so they always fall on a measure start. Two changes in one bar: the last one is written, and the
  earlier one is reported `key_change` / `dropped`. A change whose signature equals the previous bar's is reported `key_change` /
  `changed`.
- A song with no plan fields and song marks on: no plan mark is written.
- A neighbour folder that is a link: it is not followed and not changed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The MusicXML export MUST write every tempo change and key change inside the song, every doubled note and the full length
  of every note, or list each one it cannot keep in the export report, with its tick and track.
- **FR-002**: The MIDI export MUST write CC0, CC32 and then the program change for a track with a bank, and a round trip MUST keep that
  order and the detected role.
- **FR-003**: Every MIDI, MusicXML and package export MUST leave either the old file or the complete new file when it is interrupted.
- **FR-004**: With song marks on, the MIDI export MUST carry chords, section energy and tension, motifs and roles, and the import MUST
  restore them. With song marks off, the bytes MUST stay as today; with song marks on, files of songs with sections or motifs gain the new marks (an intended change; no committed hash holds such a file, re-checked by T001).
- **FR-005**: A failed replace MUST leave every other folder in the parent unchanged. Colliding safe section folder names MUST be kept
  apart (automatic clips) or refused (explicit lists).
- **FR-006**: Stored projects replay unchanged, and default exports keep their bytes. FR-001 adds export-report items only; the score bytes do not change.
- **FR-007**: No test calls a provider or spends.

### Key Entities

- **Plan mark**: a text event that carries one plan field (section energy and tension, or a motif) in the file.
- **Export report item**: kind, disposition, tick, track and detail.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the score fixture, 100% of tempo changes, key changes, doubled notes and note lengths are either in the score or in the
  report.
- **SC-002**: The bank order and the role are kept in 1 of 1 round trips.
- **SC-003**: At 5 of 5 fault points, the old file is intact or the new one is complete.
- **SC-004**: All 5 plan fields are restored, and the file without song marks is byte-identical.
- **SC-005**: 0 bytes change in the neighbour folders at every fault point.

## Assumptions

- At about 7.5 h in total, the work is split (see the plan).
- Parts AC-3, AC-4 and AC-6 are mostly met already. Their tests come first, and only the gaps they find are fixed.
- MG-3524 (export report beside the MIDI) and MG-2118 (part 1) are related. Their files are shared in places, as the plan notes.
