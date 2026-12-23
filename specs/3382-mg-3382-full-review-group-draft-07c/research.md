# Research: local match summary (MG-3382)

## R1 Where the local matches come from
- Decision: the MG-3806 combined-mode passages (all tracks, changed notes allowed, rhythm not compared).
- Rationale: they already have places in both songs and the minimum span; the summary only aggregates them.
- Alternatives: a new local detector (rejected: duplicates MG-3806); the album guard's spans (other observable).

## R2 What "global" means
- Decision: the largest top-line overlap of the reference's match rows against the report threshold.
- Rationale: the screen's existing global number; the asks contrast "under global threshold" with local matches.

## R3 Tempo-changed copies
- Decision: no new rule; rhythm is not compared by MG-3806, so a copy with scaled durations is found; the test proves it.
