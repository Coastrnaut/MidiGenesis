# Research: MG-2121 tie-break

- Decision: lowest line compared position by position (lower next pitch on an exactly equal cost, lower first pitch).
  Rationale: deterministic, explainable, and identical to what ascending candidate lists already produced, so no
  golden changes. Alternatives: smaller first step (changes outputs), random draw (the fail mode), listing order (the
  fail mode).
- Decision: noise stays a caller choice; 0.5 default for the anchored melody. Rationale: keeps MG-1537 output and its
  test. Alternative: change the default to 0 (output change for unrecorded MG-1537; rejected).
- Decision: exact equality, no tolerance. Rationale: at noise 0 costs are whole semitone sums (exact in double); a
  tolerance could alter noise > 0 outputs.
- Finding: with noise 0 `solveMinCost` makes no draw from the stream, so different seeds give the same route.
