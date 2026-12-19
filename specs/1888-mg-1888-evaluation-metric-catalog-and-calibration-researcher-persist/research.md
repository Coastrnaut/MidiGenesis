# Research: MG-1888

## R1 Why bands are degenerate
- Finding: the original set builds 12 variants per style from a few modulo parameters (tempo, progression, start bar); many
  metrics (velocity spread, durations, timing, cadence ending) are identical on every piece, so q10 == q90.
- Decision: derive variants that move exactly those dimensions.

## R2 Derived variants
- Decision: per original piece, five fixed edits: thin (drop notes by index pattern), dynamics (velocity pattern), length
  (duration scale), timing (small deterministic offsets on non-drum notes), contour-and-ending (octave-shift every
  fourth lead/arp note; final bar's chord and notes moved to the dominant). Each edit applied at one strength chosen by the
  piece variant, so values spread.
- Alternatives: more modulo variants of the builders (repeats the same values); random jitter (non-deterministic unless
  seeded; fixed index rules are simpler to read).

## R3 Readers
- Decision: only the MCP fit reads the richer set; the validity study, discovery lab and catalog/tool checks keep v1, so
  their recorded outputs and goldens stay byte-identical.

## R4 Split
- Decision: a variant inherits its source split; held-out coverage stays an honest out-of-sample check.
