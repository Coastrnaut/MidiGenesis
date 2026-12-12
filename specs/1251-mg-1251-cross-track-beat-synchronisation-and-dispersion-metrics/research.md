# Research: Cross-track beat synchronisation and dispersion metrics

All Technical Context items are resolved; no NEEDS CLARIFICATION remain.

## Beat detection

- Decision: onsets within one eighth of a beat of the grid
- Rationale: Symbolic beats are exact; replaces audio beat tracking.
- Alternatives considered: Quantize every onset to the nearest beat (counts off-beat notes as beats).

## Aggregation

- Decision: unweighted pair mean (CBS) and per-beat std mean (CBD)
- Rationale: Matches the published pairwise/dispersion structure.
- Alternatives considered: Weight pairs by note count.

## Family and registry placement

- Decision: new family `literature` appended after `seam`; per-metric `source` field names the publication.
- Rationale: the five group metrics re-implement published definitions; appending keeps existing order and values;
  the seam-frozen sources (pitch, interval, seam) stay byte-identical.
- Alternatives considered: adding to harmony.ext/form/groove/rhythm.ext (would change those families' outputs and
  fixtures).

## Relation declarations

- Decision: add one row per new id to `metric_relations_data.cpp` with existing reason keys; record the old and new
  table sha256 in the feature evidence for the lead's E41 deviation note (MG-1058 precedent).
- Rationale: `validateMetricRelationRows` requires a declaration for every registered metric.
