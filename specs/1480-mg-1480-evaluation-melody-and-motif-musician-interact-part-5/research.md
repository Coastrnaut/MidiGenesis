# Research: theme search

## R1 Inversion
- Decision: chromatic mirror around the first theme pitch; when a mirrored pitch leaves 0..127 the whole inverted theme is
  shifted by octaves into range (intervals kept).
- Rationale: the detector is transposition-invariant for `transposed`, so only intervals matter.
- Alternatives: diatonic (tonal) inversion — needs a key; left to `inverted_varied` acceptance (spec assumption).

## R2 Merge
- Decision: duplicates = same track index, same voice, same start tick; the direct reading wins. Inverted `exact` (only
  possible for a symmetric theme) and `transposed` both become `inverted`.
- Rationale: one hit per place; plain names for the common case.

## R3 Roles
- Decision: `roleName(track.role)` of the hit's track.
