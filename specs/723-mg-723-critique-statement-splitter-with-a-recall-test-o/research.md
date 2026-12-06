# Research: MG-723

- Decision: rule-based splitting. Rationale: an LLM splitter would itself be an unvalidated judge (Jacovi and
  Goldberg 2020); FActScore (Min et al. 2023) shows atomic decomposition is the unit for support checking.
  Alternatives: model-based decomposition (rejected, clarification Q1).
- Decision: references for the real-text recall from cited fact ids only. Rationale: avoids hand labels by the
  splitter's author (plan text of R6-158). Alternative: hand-annotated boundaries (rejected).
- Decision: precision from written decimals. Rationale: matches the MG-701 set's `stated.precision`
  (0.54 -> 0.005, 95.5% -> 0.0005).
