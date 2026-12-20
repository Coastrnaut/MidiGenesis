# Research: MG-2029

## R1 Similarity measure
- Decision: onset multiset F-measure (2 x matched / (na + nb)) under the best whole-unit transposition in -12..+12, slots on a 1/8-beat grid.
- Rationale: transposition-invariant, label-free, robust to a few changed notes; a held pedal contributes one onset only.
- Alternatives: pitch-class chroma per bar (loses rhythm, confuses sections over the same chords); edit distance on melody (needs a lead track choice).

## R2 Units
- Decision: sections when present (labels ignored), otherwise 4-bar blocks.
- Rationale: matches the clarification; boundary detection is a later part of CAP-0450.

## R3 Evidence floor
- Decision: fewer than 4 onsets: never a repeat.
- Rationale: covers the held pedal and near-empty sections; 4 is the smallest motif size used elsewhere in the analysis module.

## R4 Threshold
- Decision: 0.8.
- Rationale: allows about one changed onset in five; distinct random material scores well below (expected < 0.3).
