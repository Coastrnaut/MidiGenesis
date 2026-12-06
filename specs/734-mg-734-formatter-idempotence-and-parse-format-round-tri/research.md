# Research: MG-734

- Decision: property-based round-trip checks with greedy delta-debugging minimisation. Rationale: Hanford 1970 and
  Purdom 1972 motivate grammar-driven test sentences (here MG-726); Godefroid, Kiezun & Levin 2008 and Aschermann et al.
  2019 show grammar-based inputs reaching deep parser and printer paths; delta debugging gives 1-minimal reproductions.
  Alternatives: hand-written golden pairs only (rejected: they do not scale to the grammar).
- Decision: shrink over the canonical JSON tree. Rationale: array elements are statements and list items, object members
  are block items, so one generic reducer covers every statement kind. Alternative: text line deletion (rejected:
  breaks blocks and gives non-loading candidates).
