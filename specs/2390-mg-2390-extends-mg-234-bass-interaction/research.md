# Research: MG-2390

## R1 Reuse versus copy of the properties
- Decision: new slots in the MG-234 suite file reuse `properties()` and `validInputs()`.
- Rationale: clarification 3; the separation is tested on exactly MG-234's evidence.
- Alternatives: a new file with copied oracles (two copies drift).

## R2 How a separation routine reports
- Decision: one helper returns the list of (property, strategy) pairs that hold for every run, plus the strategies with
  no notes; the real slot requires both lists empty; the planted slot requires the vacuous property to appear.
- Rationale: one routine for real and planted (the planted check proves the routine can fail).

## R3 Refusals
- Decision: a run whose registry call fails counts as "refused" and does not count as the property holding; a strategy
  with zero runs that produced notes fails FR-002.
