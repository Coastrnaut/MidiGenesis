# Research: Structureness indicator metric

All Technical Context items are resolved; no NEEDS CLARIFICATION remain.

## Repetition search

- Decision: diagonal block means with a 0.75 threshold and greedy non-overlap
- Rationale: Bars are aligned in symbolic data; no time warping needed, cost O(N^3) bounded by the 256-bar cap.
- Alternatives considered: Full Muller path-family DP (warping, meant for audio frames).

## Feature

- Decision: 12-bin pitch-class duration per bar, cosine similarity
- Rationale: Symbolic counterpart of chroma used by the published SI.
- Alternatives considered: Onset patterns (would measure rhythm repetition, not the published chroma).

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
