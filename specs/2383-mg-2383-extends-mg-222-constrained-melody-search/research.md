# Research: MG-2383

## R1 Oracle independence
- Decision: the oracle enumerates every assignment (odometer over the allowed sets) and checks the neighbour rules
  itself (|b-a| <= maxLeap; a != b when repeats are off); it calls no MG-222 function.
- Rationale: FR-002; a shared helper would let one bug pass both sides.
- Alternatives: comparing against countSolutions (shares the DP code).

## R2 Space shape
- Decision: clarification 1 (1-3 cells, six pitch sets incl. the empty set, leap 0/1/2/4, repeats on/off); cells are one
  beat (480 ticks) long, start at k*480, velocity 85, no step flags.
- Rationale: small enough for exhaustive runs, rich enough for both verdicts (empty set and leap 0 give infeasible).

## R3 Solvers covered and their non-binding settings
- Decision: solveMinCost (noise 0), solveForwardChecking (leapThreshold 128, maxRepeats 8: history rules never bind on 3
  cells with pitches 60..66), solveBidirectional, solveBeam (width 64), sampleUniform, solveIntervalBudget (one band from
  slot 0, lo 0, hi 256). Failure code expected: search.infeasible.
- Rationale: these are the six MG-222 solver families of melody_search.h; the seventh MG-222 strategy (rhythm
  conditioned) builds its own problem from a context and is outside this subset.

## R4 Interval-pattern comparison for the Markov sets
- Decision: compare sequences by their interval lists (Markov learns intervals); a sequence with fewer than 2 pitches is
  never matched; a copy is a run of W-1 equal consecutive intervals; per walk/corpus pair only the earliest window is
  listed (walk start, then corpus start).
- Alternatives: pitch equality (misses transposed copies).

## R5 Placement and outputs
- Decision: report in generators.h beside trainMarkov/sampleMarkov; library only (clarification 5), no JSON schema.
