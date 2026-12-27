# Research: MG-3919

- Decision: a case of the existing program. Rationale: the MG-1585 fixture helpers (sections, template form, BPM tolerance) are
  there already. Alternative: a new program (more registration, the same helpers copied).
- Decision: check by `bpmAt` at listed ticks plus one tick before each change. Rationale: it checks the offset exactly without
  depending on how many points the adaptation writes. Alternative: compare the point list (would break on an extra equal point).
- Decision: the planted fault is a copied map. Rationale: no product switch is needed for a test-only part.
