# Research: MG-3334

## R1 Matching

- Decision: group notes of A and B (B's ticks scaled to A's PPQ) by (track name, channel, onset, pitch). Within a group,
  first remove exact (duration, velocity) matches as multisets; then pair the rest in sorted order: a pair with another
  duration is note_length, else note_velocity; leftovers are note_lost (A) or note_added (B).
- Rationale: the ask wants the reason per note; a length change reported as lost plus added would be two false entries.
- compareNotes stays as it is (its counts are pinned against the e07 Python oracle).

## R2 Bar and beat from a file

- Decision: walk A's metre map ([tick, num, den], 4/4 when none): bar length = num * ppq * 4 / den, beat = ppq * 4 / den;
  bar and beat from 1; offset = ticks after the beat.

## R3 Risks from the writer itself

- Decision: `compositionToSmf(song, SmfExportVersion::V3, &report)` and read `report.rewrites`, `keyApprox`, `tuningGaps`;
  bars and beats from the song's own time map (`tickToBar`, `ticksPerBeat`).
- Rationale: FR-006 (same writer, same count).

## R4 MusicXML drops

- Met by MG-1603/MG-2117: `ScoreImport::notRead`, printed by `midigenesis score-check --json` as `not_read` entries
  {kind, part, part_name, bar, detail}. Proof: core.musicxml_import_foreign (grace_note in bar 2, repeat in bar 3, ...) and
  cli.score_check; this feature adds a JSON-shape assertion in test_smf_located.

## R5 The 13 asks

All carry one text; AC-1..AC-13 are met together by US1 (event list), US3 (dropped list, existing) and US2 (overlap
listing). None needs a missing predecessor.

## Event order

- Decision: events are sorted by (tick, track name, pitch, id) with a stable sort.
- Rationale: repeated runs give the same bytes, and a reader scans the song from start to end.
- Alternatives considered: grouping by track first (harder to read against the music's timeline).
