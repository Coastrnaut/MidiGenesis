# Research: MG-2520 part 1

## R1 Source of the split
- Decision: each row's existing `costSource` (MG-463), so the attribution can never disagree with the per-attempt table.
- Alternatives: recomputing from the record fields - rejected (a second rule that could drift).

## R2 Numerator of the cost per completed attempt
- Decision: reported + reservation micros of all counted rows (failed-but-sent attempts cost money too); a lower bound
  when any counted row is unknown.
