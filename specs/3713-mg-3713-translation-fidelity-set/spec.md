# Feature Specification: Translation fidelity test set (MGChart and MIDI round trips)

**Feature Branch**: `feat/mg-3713-translation-fidelity`

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-3713 (owner decision 253, "yes, allocate the translation fidelity test set"). Research's frozen definition
`research-fidelity.md`, sha256 `ef73b4f74b57ed93f3b4579e46250dc71f87b94b906f548559fddfc8caa5e288` (v1 plus
amendment 1), held in MidiGenesis-tmp/steer-dialogue/quality-metrics. This spec implements that definition; where the
two differ, the pinned definition wins and the difference is a defect in this spec.

## Clarifications

### Session 2026-12-18

- Q: What converts MIDI to MGChart for set B (and chart 1 MIDI back to chart 2 for set A)? → A (lead default, reversible;
  flagged to the lead): the product has no whole-song MIDI → MGChart importer today (`chart-write --notes-from-midi`
  fills one lane of an existing chart; `midi-export` goes chart → MIDI only). The runner takes the importer as one
  named stage. Until a product importer exists, every member that reaches that stage gets category 2 (import refusal,
  reason `no_midi_to_mgchart_importer`), counted in the end-to-end denominator, never excluded. A new importer is a new
  MG id; the set is then re-run in full on that binary, keeping this run as a record (definition section 4).
- Q: When is the run of record made? → A (lead, 2026-12-18): not until the lead and owner decide on a whole-song
  importer, because research's rule keeps the first run; a run refusing every set B member would become the permanent
  first result. This feature delivers the runner, the planted tests, set A's chart → MIDI leg and the member lists; the
  run of record is a separate, later step.
- Q: Which importer? → A (owner via the lead, 2026-12-18): MG-3714, a whole-song MIDI → MGChart importer, is built
  first. The runner's import stage calls MG-3714's CLI, which is named by `--import-command` at run time. Without that
  option the stage records category 2 `no_midi_to_mgchart_importer`. The run of record waits for MG-3714 and MG-3712 in
  a gated drop.
- Q: Which dialect does set A export with? → A: each original's own recorded dialect (funk for funk v1); the member list
  carries it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Measure chart-first fidelity on the factory originals (Priority: P1)

A researcher wants to know whether MidiGenesis's own song format (MGChart) survives being written to MIDI and read back.
They give the runner the hashed member list of set A (the 400 original factory songs, both batches) and get one loss
report: for each song, whether chart 1 → MIDI 1 → chart 2 → MIDI 2 is lossless, MIDI 1 compared with MIDI 2 and chart 1
compared with chart 2, with every difference placed in one of the 16 loss categories.

**Why this priority**: set A is fully under the project's control and is the 95% end-to-end claim.

**Independent Test**: planted synthetic chart songs, one per loss category that can arise in a chart-first trip, each
produce exactly that category; an unaltered planted song is lossless.

**Acceptance Scenarios**:

1. **Given** a hashed set A list, **When** the runner runs, **Then** it writes per-song rows in MidiGenesis-tmp and one
   aggregate report (counts per category and per level, end-to-end and conditional lossless shares with Wilson 95%
   lower bounds, the pass verdict for set A at 95% end to end).
2. **Given** a member whose MGChart source is missing or fails to parse, **When** the runner runs, **Then** it counts it
   as category 1 (input parse failure) in the end-to-end denominator and never drops it.
3. **Given** the same inputs and binary, **When** the run is repeated, **Then** the report and the rows are
   byte-identical.

### User Story 2 - Measure MIDI-first fidelity on known songs (Priority: P2)

The researcher draws set B from the selected combined corpus (fold 0 only): 200 Lakh and 200 GigaMIDI files, in each
source the files with the lowest sha256("fidelity-v1:" + file sha256). The runner runs MIDI 0 → chart → MIDI 1 and
compares MIDI 0 with MIDI 1.

**Why this priority**: it is the 90% conditional claim, and it needs MG-3709's corpus and folds first.

**Independent Test**: a synthetic corpus list with planted fold and source columns gives a deterministic draw; planted
MIDI files show each loss category and each normalisation.

**Acceptance Scenarios**:

1. **Given** a corpus list with source and fold columns, **When** the draw runs, **Then** it takes 200 per source from
   fold 0 by the stated hash order, writes the member list and its sha256 before any round trip, and refuses when a
   source has fewer than 200 fold-0 files (stating the count).
2. **Given** set B rows, **When** the report is written, **Then** it gives the conditional and end-to-end lossless shares
   with Wilson lower bounds, the pass verdict at 90% conditional, and descriptive breakdowns by source and genre.
3. **Given** set B examples, **When** the report or rows show the first three differing items, **Then** they give only
   positions and numbers, never musical excerpts, and nothing from set B is committed.

### User Story 3 - Trust the comparator (Priority: P1)

A reviewer wants proof that the comparator counts real losses and ignores encoding differences.

**Independent Test**: one planted synthetic case per loss category (16) yields that category first; one planted case
per normalisation (7) yields a lossless verdict.

**Acceptance Scenarios**:

1. **Given** two MIDI files that differ only by running status, note-off written as note-on velocity 0, event order
   within a tick, SMF format or chunk order, end-of-track position, delta encoding, or a PPQ change that maps every time
   exactly, **When** they are compared, **Then** the verdict is lossless.
2. **Given** a PPQ change where one onset or duration falls off the target grid, **When** compared, **Then** it is a
   loss (onset or duration changed).

### Edge Cases

- Same-pitch overlapping notes are compared as they appear in the source; a merge or split is category 5.
- A part present in one file and absent in the other, or with a different (channel, program, drum flag), is category 10
  unless its notes alone explain it (first applicable category wins, in the frozen order).
- Program changes after the first note, controllers, pitch bend and aftertouch are reported as category 14 loss but are
  not required for a lossless verdict; key signature (13) and text, lyric or marker (15) likewise reported only.
- An export or import refusal (for example the range gate or an unknown instrument) is category 2 with the stated
  reason, counted in the end-to-end denominator.
- A file with zero notes still compares tempo map and time signatures.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The runner MUST pin the frozen definition by sha256 and refuse to run when the file it is given has a
  different sha256.
- **FR-002**: Member lists (set A and set B) MUST be written with each file's sha256 and hashed before any round trip;
  the run refuses a list whose sha256 differs from the one recorded.
- **FR-003**: Set A MUST be exactly the 400 factory originals of both batches; a title with no MGChart source is
  category 1.
- **FR-004**: Set B MUST be drawn only from the selected corpus, fold 0, 200 per source (Lakh, GigaMIDI), lowest
  sha256("fidelity-v1:" + file sha256) first.
- **FR-005**: Times MUST be compared in ticks after rescaling both files to the source PPQ; an off-grid time is a change.
- **FR-006**: Note level: per part, the multiset of (pitch, onset, duration, velocity) MUST be identical.
- **FR-007**: Track level: parts MUST be matched by (channel, program, drum flag); track order and names are reported
  only.
- **FR-008**: Meta level: the tempo map (tick and microseconds per quarter) and time-signature changes MUST be
  identical; key signature, text, lyrics and markers are reported only.
- **FR-009**: Controllers, pitch bend, aftertouch and program changes after the first note MUST be reported as loss
  (category 14) and MUST NOT fail the lossless verdict.
- **FR-010**: Every difference MUST be placed in exactly one of the 16 frozen categories, the first that applies, and
  each file's row MUST give counts per category and the first three differing items (positions and numbers only).
- **FR-011**: The seven normalisations of amendment 1 MUST never count as loss.
- **FR-012**: The report MUST give, per set, end-to-end and conditional lossless shares with Wilson 95% lower bounds,
  the verdict (A end to end ≥ 95%, B conditional ≥ 90%), and for set B descriptive breakdowns by source and genre. No
  member is excluded.
- **FR-013**: Reruns with the same inputs and binary MUST be byte-identical.
- **FR-014**: Per-song rows, member lists and dataset files MUST stay in MidiGenesis-tmp; the runner MUST refuse an
  output folder inside a Git working tree. Only aggregate counts and hashes are committed.
- **FR-015**: The run of record MUST record the binary's sha256 and source commit before the first round trip, run once
  on a gated build containing MG-3712 and MG-3714 (both sets need the importer), and use one binary for the whole set.
- **FR-016**: Tests MUST use synthetic files only: one planted loss per category and one planted normalisation each.
- **FR-017**: The runner MUST be Qt-free and part of the evidence tool, and never contact a network or provider.

### Key Entities

- **Member list**: set id, path, file sha256, source and genre (set B); its own sha256.
- **Round-trip row**: member, stage reached, lossless verdict, per-level verdicts, counts per category, up to three
  examples.
- **Loss report**: per set and per level counts, shares, Wilson bounds, verdict, binary sha256, definition sha256,
  member list sha256.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All 16 planted loss cases are classified in their category and all 7 planted normalisation cases are
  lossless (23 of 23).
- **SC-002**: Two runs on the same inputs give byte-identical reports and rows.
- **SC-003**: The committed evidence contains only aggregate counts and hashes: no file path, MD5 or per-song row.
- **SC-004**: The run of record reports set A and set B verdicts against 95% and 90%, with the shortfall's category
  table when either fails.

## Assumptions

- The chart → MIDI and MIDI → chart conversions are the product's existing ones (midi-export and the chart import
  path), run in process from the same build; no new conversion is added here. A fix found here is a new MG id.
- The 400 factory originals and their MGChart sources sit in MidiGenesis-tmp as recorded by the factory batches.
- Set B waits for MG-3709's selection (corpus.tsv with source and fold columns); set A can run first.
- Genre for the set B breakdown comes from the corpus file's genre column, descriptive only.
