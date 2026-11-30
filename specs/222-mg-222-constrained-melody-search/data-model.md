# Data model: MG-222

- **SearchSlot**: `start` (tick), `duration` (tick > 0), `allowed` (sorted unique MIDI pitches), `stepIn` (interval into the slot <= 2 semitones), `stepOut` (interval out of the slot <= 2), `velocity` (1..127).
- **MelodyProblem**: `slots` (ordered, non-overlapping), `maxLeap` (>= 0 semitones). Validation: no slot with an empty `allowed` set unless the problem is to be reported infeasible; slots non-empty, else `search.invalid`.
- **ForwardCheckOptions**: `leapThreshold` (semitones; a larger leap must be followed by a contrary step), `maxRepeats` (>= 1), `nodeBudget` (<= 200000).
- **Solution**: vector of pitches, one per slot; satisfies every unary and binary rule (`satisfies(problem, pitches)`).
- **Failure codes**: `search.invalid` (malformed problem), `search.infeasible` (no solution exists), `search.budget_exhausted` (bounded search gave up).
