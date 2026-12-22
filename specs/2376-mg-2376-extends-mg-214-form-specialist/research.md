# Research: MG-2376

- Decision: measure the cross-instrument return in analysis with the MG-214 event rule over all pitched track pairs.
  Rationale: adherence (analysis) must not depend on orchestration; the rule is small. Alternatives: call
  `orch::formSectionSimilarity` (layering inversion), use motif tags (absent on imported MIDI, the AC's case).
- Decision: best pair = highest similarity, ties by source track index then carrier track index. Rationale:
  deterministic, matches MG-214's "earliest reference" tie rule.
- Decision: the open device writes `V` plus a half-cadence goal in a section-owned harmony copy. Rationale: a shared
  harmony would change other sections (FR-006); MG-152 already checks a half cadence when both chords are roman.
  Alternatives: replace the chord in place (changes every section using that harmony), lower the energy (does not
  remove tonic closure).
- Decision: the label is a fixed string. Rationale: an exact test; no metric value touched.
- CHART check: `grep -rn "adherence\|formReview" src/analysis/*chart*` finds nothing; neither output feeds the CHART,
  so no research ruling is needed.
