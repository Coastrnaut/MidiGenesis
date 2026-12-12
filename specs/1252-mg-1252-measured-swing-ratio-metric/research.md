# Research: Measured swing ratio metric

All Technical Context items are resolved; no NEEDS CLARIFICATION remain.

## Ratio basis

- Decision: inter-onset times
- Rationale: Published swing ratio is defined on onsets (beat upbeat durations).
- Alternatives considered: Note durations (articulation would change it).

## Summary

- Decision: median
- Rationale: Robust to fills and odd pairs.
- Alternatives considered: Mean.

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
