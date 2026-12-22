# Research: MG-2707

## R1 Song reference
- Decision: the localisation's typical bar value (MetricLocalization typicalBar) of each version.
- Rationale: MG-749 traced unchanged-value flips to this song-median normalisation; it is what moved.
- Alternatives: the global metric value (not what the flag compares against).

## R2 Which after-version
- Decision: the round's transaction applied to a copy of the version before (kept or not), the same version the round
  measured (its revision equals ir.after.revision); if the copy cannot be built, no list is written.

## R3 Record compatibility
- Decision: optional JSON fields written only when reclassified_total > 0; the reader defaults to empty/0. The schema id stays
  mg.critique.round/1 (additive, optional).
- Alternatives: a new schema id (would refuse old readers' records for no gain).

## R4 Bound
- Decision: at most 64 entries (metric then bar order), reclassified_total counts all.
