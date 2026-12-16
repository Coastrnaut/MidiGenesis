# Research: Cantus harmonisation shows the candidates it rejected

## R1. Shared code path vs a copy
- Decision: one internal search with an optional trace pointer.
- Rationale: a copy could drift and stop matching the plain result; the trace pointer adds no random draws, so the
  plain path keeps its exact draw sequence.

## R2. Dead ends
- Decision: a candidate that was drawn and then left without a complete continuation is a `dead-end` rejection at its
  position (with its previous pitch).
- Rationale: that is the backtracking AC-7 names; the other rules are filters applied before drawing.

## R3. Report bound
- Decision: dedupe on (position, pitch, previous, rule), keep 256, count all.
- Rationale: the search budget is 200000 nodes; an unbounded list could be very large.
