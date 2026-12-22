# Feature Specification: Package export fidelity report, part 2 of 2 (MG-2614)

**Feature Branch**: `feat/r7-g032-export` (spec folder `specs/2614-mg-2614-extends-mg-648-package-export-fidelity-report-part-2-of-2`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger row MG-2614 (extends the passed MG-648; source R8-341; group R7-G032, owner decisions 297, 311, 323). AC-1:
parse all three onsets/durations back; each unsupported datum is reported explicitly. AC-2: export dynamics markings in
MusicXML (test backlog.r8_341.ac02; planted: the passed MG-648 behaviour, velocities dropped, must fail). AC-3: both a
complete drop report and matching note intervals. AC-4: the bundle contains per-format drop counts, the export structure
check and a visible import diagnosis. AC-5: emitted overlap incidence plus integer per-category loss counts in both paths.

## Current state

- MG-648 writes `export_report.json`: one item per dropped, changed or fixed detail, per target file, plus the score's
  structure check (`musicxmlStructure`). MG-1266 writes dynamics marks from velocities (the report says "changed").
  MG-2319 adds the interchange level with a score read-back (counts). Nothing reads the MIDI files back, the report holds
  no per-format counts, and overlaps that reach the written files are not counted.

## Clarifications

### Session 2026-12-21

- Q: What does each planted fault of the five tests take away? → A: ac01 a format left out of the block; ac02 a velocities item set to "dropped" (the passed MG-648 behaviour); ac03 a rewrite item removed from the drop report while the file still differs; ac04 the structure check or read-back block removed; ac05 a loss count that is not an integer or a missing category. Each test runs its check against the planted report and expects it to fail.
- Q: Does the fidelity block depend on the round-trip option of MG-2991? → A: No. It is always written; MG-2991's report stays opt-in and holds the per-note detail.
- Q: How are the per-track files counted when a song has empty tracks? → A: `files` counts written per-track files; notes are compared only for tracks with notes.
- Q: Is "each unsupported datum reported explicitly" met by counts? → A: Each datum the score or MIDI cannot carry stays one report item (MG-648); the fidelity counts add the read-back side, so a datum missing from both is visible as a count with no item, which the ac03 test rejects.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every format read back, counted the same way (Priority: P1)

A musician opens `export_report.json` and sees, for each of the three written formats (the full MIDI file, the per-track MIDI
files together, the score), whether it was read back, how many notes the song has and how many came back, how many came
back with the same pitch, start and length, how many same-pitch notes overlap in the written file, and an integer count per
loss category; next to it, how many report items name that format.

**Independent Test**: export a planted song; the fidelity block has three formats, all read back, with the expected counts.

**Acceptance Scenarios**:

1. **Given** a planted song with an off-grid onset, a same-pitch overlap and staccato, **When** it is exported, **Then**
   `fidelity.formats` holds `full_composition.mid`, `tracks` and `score.musicxml` in that order, each `read_back.ok`, with
   `notes`, `read`, `matched_intervals`, `overlaps`, `drop_items` and `losses` holding all six categories as integers.
2. **Given** the full MIDI file, **When** read back, **Then** `matched_intervals` equals `notes` minus the notes the writer
   rewrote, and every rewrite shows as a drop item of that file (the drop report is complete).

---

### User Story 2 - Dynamics in the score (Priority: P1)

Velocities become dynamics marks in the score, and the report says "changed", never "dropped" (MG-1266, proved here).

**Acceptance Scenarios**:

1. **Given** rising and falling velocities, **When** the score is written, **Then** it holds `<dynamics>` marks and no
   velocities item is "dropped"; a report that says "dropped" (the passed MG-648 behaviour) is rejected by the test.

---

### User Story 3 - The diagnosis is in the bundle (Priority: P2)

The bundle's report holds the per-format counts, the structure check and the read-back (import) diagnosis, so a person sees
them without running anything else.

**Acceptance Scenarios**:

1. **Given** any export, **When** `export_report.json` is read, **Then** it holds `fidelity`, `musicxmlStructure` and
   `interchange.read_back`.

### Edge Cases

- No score (score export off): the score format is listed with `read_back.ok` false and the error "not written".
- A track without notes has no per-track notes to compare; `tracks.files` counts every written per-track file.
- Muted tracks left out (exclude-muted): only the written files are compared, against the song that was heard.
- A file that cannot be read back: `read_back.ok` false with the reader's error; counts are 0.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every bundle's `export_report.json` MUST hold `fidelity.formats`, three entries in the order
  `full_composition.mid`, `tracks`, `score.musicxml`.
- **FR-002**: Each entry MUST hold `read_back {ok, error}`, `files`, `notes`, `read`, `matched_intervals`, `overlaps`,
  `drop_items` and `losses` with the integer categories `note_missing`, `note_added`, `note_start`, `note_length`,
  `velocity`, `articulation` (always all six).
- **FR-003**: Notes are matched by part, pitch and nearest start within a 1/32 note; `matched_intervals` counts matched notes
  with the same start and length; `note_start`/`note_length` count matched notes whose start/length differ; `velocity` and
  `articulation` count matched notes whose value differs (the MIDI files carry no articulation, so every articulated note
  counts there).
- **FR-004**: `overlaps` counts pairs of same-pitch notes of one part where the later starts before the earlier ends, in the
  read-back file.
- **FR-005**: `drop_items` counts the report items whose target is that format (`tracks/` targets for `tracks`).
- **FR-006**: The MIDI bytes never change; the score changes only as MG-2319/MG-2991 require.
- **FR-008**: The drop report is complete when every format whose read-back shows a note loss (note_missing, note_added,
  note_start or note_length above 0) also has at least one drop item; the tests check this rule.
- **FR-007**: Tests backlog.r8_341.ac01..ac05 prove AC-1..AC-5, each with a planted fault that must fail.

### Key Entities

- **Format fidelity**: target, read_back, files, notes, read, matched_intervals, overlaps, drop_items, losses (six integers).

## Success Criteria *(mandatory)*

- **SC-001**: 3 of 3 formats read back on the planted song.
- **SC-002**: The full MIDI file matches 100% of the notes it did not rewrite.
- **SC-003**: Every loss count is an integer and all six categories are present for each format.
- **SC-004**: 5 of 5 planted faults are caught.

## Assumptions

- "All three" are the three written formats: full MIDI, per-track MIDI and the score (variations and the format 0 copy are
  derived files and stay out).
- Per-track files are compared with their own track; tracks are paired by the file's index.
- The report grows by one block; the planted export report golden changes and is named with old and new hash.
