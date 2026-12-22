# Research: MG-3320

## R1 Which chord guess

- Decision: `analysis::soundingChord(song, barStart, barEnd)` (MG-3833) per bar.
- Rationale: it already reads only the pitched tracks (drums and channel-10 tracks excluded) and never the declared chords;
  reuse keeps one chord guess in the product.
- Alternatives: estimateImportedForm on a copy with chords cleared (half-bar grain, also sections; more than needed);
  a new template matcher (a second guess to keep in step).

## R2 Grain and bar count

- Decision: one row per bar from bar 1 to the bar of the last note end; refuse above kEstimateMaxBars (1024) with
  `theory.harmony_notes.too_long`.
- Rationale: matches the estimate's limit; the spec's assumption.

## R3 Beat and offset

- Decision: `timeMap.tickToBar(start)` gives bar and tick in bar; beat = tickInBar / ticksPerBeat(bar) + 1, offset =
  tickInBar % ticksPerBeat(bar).

## R4 Agreement

- Decision: agree when the declared chord's root equals the heard root and the sorted pitch-class sets are equal; unknown
  when either is missing; else differ.

## R5 The 14 asks

All 14 asks (CX002-0001 .. CX016-0263) carry the same text and are met by the same map: AC-1 whole map from the notes
(US1), AC-2 non-chord tones located (US2), AC-3 readable through the studio command (US3). The MG-637 part of the ask
("warns at compile time from the plan, not from rendered notes") is the reason for this feature, not a change to MG-637:
MG-637's warnings stay as they are. No ask needs a missing predecessor.

## Bars with no heard chord

- Decision: such a bar lists no non-chord tones.
- Rationale: a non-chord tone is measured against the heard chord; with none, every note would be listed and the list would mean nothing.
- Alternatives considered: listing every note of the bar (noise), or using the declared chord (breaks FR-001 and FR-004).
