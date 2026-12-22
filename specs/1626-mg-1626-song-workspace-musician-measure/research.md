# Research: MG-1626

- Decision: name partial overlaps as left-out parts, reason `partial_overlap`. Rationale: the merge already lists left-out
  parts (MG-3563) in its result; a conflict would block commits. Alternative: bring them in (rejected: changes bars outside
  the choice) or cut them at the edge (rejected: the AC forbids truncation).
- Decision: only items the alternative changed (incoming differs from current). Rationale: unchanged items lose nothing.
