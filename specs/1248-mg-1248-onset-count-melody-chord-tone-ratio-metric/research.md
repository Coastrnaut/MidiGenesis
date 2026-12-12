# Research: Onset-count melody chord-tone ratio metric

All Technical Context items are resolved; no NEEDS CLARIFICATION remain.

## Melody definition

- Decision: MG-617 melody line (melodyLineOf)
- Rationale: Matches every other melody metric; the paper uses a single-line melody.
- Alternatives considered: Lead-role tracks only (misses songs without a Lead role).

## Chord-tone test

- Decision: pitch-class membership in the chord event, tensions excluded
- Rationale: Published definition; tension-aware view already exists (harmony.chord_tone_duration).
- Alternatives considered: Honour analysis.tensions (diverges from the source).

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
