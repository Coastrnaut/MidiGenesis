# Research: Melodic anchoring index metric

All Technical Context items are resolved; no NEEDS CLARIFICATION remain.

## Structural notes

- Decision: rule: on a beat of the first meter, or at least one beat long
- Rationale: Deterministic, explainable approximation of the paper's hand annotation (inflections about one fifth of notes).
- Alternatives considered: Metric-weight thresholds or step-approach tests (more parameters, no published rule).

## Anchoring tones

- Decision: chord event pitch classes only
- Rationale: Paper splits chord tones (root, third, fifth, tetradic) from tensions.
- Alternatives considered: Count declared tensions as anchors.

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
