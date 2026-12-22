# Feature Specification: MG-3334 Located MIDI differences, score drops and overlap losses

**Feature Branch**: `feat/g-engines-7` (spec directory `3334-mg-3334-full-review-group-draft-04a`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3334, full-review group DRAFT-04a (13 asks, all with one text): "event list with bar/beat/diagnostic id (smf
diff gives per-track counts and F1 only), MusicXML import dropped[], overlap loss listing". Traces: P-E-0183, RR19-0030,
RR21-0001, CX007-0099, CX007-0241, CX008-0120, CX015-0045, CX015-0125, CX015-0460, CX016-0024, CX016-0025, CX016-0222,
CX016-0329. Siblings MG-3335, MG-3337 and MG-3485 stay separate.

## Background

`studio smf diff --what notes` reports how many notes each track lost or gained and an onset/pitch F1, but not which notes,
where. The MIDI writer shortens a note that overlaps a later note of the same key and track (never silently: the export
report counts and describes them in ticks), but nothing lists them by bar and beat before export. MusicXML import already
lists what it did not take over, per part and bar (MG-1603, MG-2117: `midigenesis score-check --json` gives `not_read`
with kind, part and bar), so that part of the ask is met and is proved here, not built again.

## Clarifications

### Session 2026-12-21

- Q: Which MIDI writer does the risk listing describe? → A: the current one (export version 3), the one every new export uses.
- Q: Which overlaps are at risk? → A: only the writer's own rule: two notes of the same key on the same track; notes on different tracks are never rewritten and never listed.
- Q: Where does `smf risks` read its song? → A: the project branch head (--project, --branch), as the theory commands do; it writes no file.
- Q: Where is a tuning gap placed, which has no single tick? → A: bar 0 and beat 0 (no bar), with the track and the number of notes.
- Q: In what order are diff events listed, so repeated runs give the same bytes? → A: by tick, then track name, pitch and id (a stable order).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See each differing note by bar, beat and track (Priority: P1)

A musician compares an exported MIDI file with a re-imported or edited one and gets one entry per differing note: what
happened (a diagnostic id), the track, the bar and beat, the pitch and the ticks.

**Independent Test**: two planted files that differ by one lost note, one added note, one note of another length and one
of another velocity give exactly four events with the ids smf.diff.note_lost, smf.diff.note_added, smf.diff.note_length,
smf.diff.note_velocity at the planted bars and beats.

**Acceptance Scenarios**:

1. **Given** file A with a note at bar 2 beat 3 that file B lacks, **When** the notes are compared with events, **Then** one
   smf.diff.note_lost event names that track, bar 2, beat 3, its pitch and tick.
2. **Given** a note whose length differs and one whose velocity differs, **When** compared, **Then** each gives one
   note_length or note_velocity event (not a lost plus an added note).
3. **Given** identical files, **When** compared, **Then** the event list is empty.
4. **Given** the command without the events option, **When** it runs, **Then** its output is byte-identical to before.
5. **Given** a file in 3/4, **When** a note at tick 2.5 beats of bar 4 differs, **Then** its beat is counted in that file's metre.

### User Story 2 - See at-risk overlaps before export (Priority: P1)

A musician asks, before exporting, which notes the MIDI writer will shorten, and gets each with track, pitch, bar and beat,
the ticks lost and a diagnostic id.

**Independent Test**: a planted song with two overlapping notes of the same key on one track lists exactly one
smf.overlap_shortened entry with the earlier note's bar, beat, old and new end, and ticks lost; a song with no overlap lists none.

**Acceptance Scenarios**:

1. **Given** the planted overlap, **When** the risks are listed, **Then** one entry gives track, pitch, bar, beat, the earlier note's end and new end, and the ticks lost.
2. **Given** a unison double that the writer moves, **When** listed, **Then** its entry is smf.overlap_moved with the later note's old and new start.
3. **Given** a song whose key the MIDI key signature cannot hold, **When** listed, **Then** one smf.key_approximated entry names its bar.
4. **Given** the listing, **When** the same song is exported, **Then** the count of smf.overlap_shortened entries equals the export's overlap rewrite count.

### User Story 3 - What a score import dropped (Priority: P2)

A musician imports a MusicXML score and sees each thing that was not taken over, with its kind, part and bar.

**Acceptance Scenarios**:

1. **Given** a score with grace notes and repeats, **When** checked, **Then** each dropped thing is listed with kind, part
   and bar (already met by score-check --json `not_read`, MG-2117; proved by core.musicxml_import_foreign and a JSON-shape assertion here).

### Edge Cases

- Files with different PPQ: B's ticks are scaled to A's PPQ; a tick that does not scale exactly is rounded down and the
  event says so (exact false).
- Several equal notes: matched as multisets; only the surplus is reported.
- A note in a track B does not have: reported as lost with A's track name.
- A song without notes lists no risks.
- `--events` with `--what events` or `--what maps` is refused with studio.usage.events (exit 2) and no result.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio smf diff --what notes --events` MUST add an `events` array: one entry per differing note with id,
  track name, bar (from 1), beat (from 1), offset in ticks, tick, pitch, channel, and for length and velocity the A and B values; events are ordered by tick, then track name, pitch and id.
- **FR-002**: Bar and beat MUST be counted from file A's metre map at A's PPQ (4/4 when it has none).
- **FR-003**: Without `--events` the command's output MUST be byte-identical to the current output.
- **FR-004**: Notes MUST be matched by (track name, channel, onset, pitch); a matched pair with another duration gives
  smf.diff.note_length, else another velocity gives smf.diff.note_velocity; unmatched notes give note_lost (A) or note_added (B).
- **FR-005**: A read-only studio command `smf risks` MUST list, for the branch head, every at-risk event of the MIDI export
  (current writer version): smf.overlap_shortened, smf.overlap_moved, smf.key_approximated, smf.tuning_gap, each with
  track (where it applies), bar and beat; schema mg.smf.risks/1.
- **FR-006**: The overlap entries MUST be the export's own rewrites (the same writer, not a second guess), one smf.overlap_shortened
  entry per rewrite (a moved unison double adds an smf.overlap_moved entry), so the shortened count equals the export
  report's overlap rewrite count.
- **FR-007**: No exported file, golden, pinned hash or existing command output changes.

### Key Entities

- **Diff event**: id, track, bar, beat, offset, tick, pitch, channel, a/b values.
- **Export risk**: id, track, track name, pitch, bar, beat, ticks (old, new), ticks lost.

## Success Criteria *(mandatory)*

- **SC-001**: The four planted differences give exactly four events with the right ids, bars and beats.
- **SC-002**: The planted overlap gives exactly one risk entry; its count equals the export's rewrite count in 100% of the checked songs.
- **SC-003**: Without the option, the diff output is unchanged (compared byte for byte).
- **SC-004**: Each assertion fails when its behaviour is planted out (events dropped; metre ignored; a rewrite not listed).

## Assumptions

- The 13 asks share one text and are met by US1-US3 together.
- Dependencies: the SMF diff (MG-917..919), the export overlap rewrites (C08) and MG-2117 passed.
