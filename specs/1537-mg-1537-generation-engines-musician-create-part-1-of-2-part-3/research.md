# Research: Melody generation keeps fixed anchor notes

## R1. Solver
- Decision: the exact DP `solveMinCost` with seeded noise.
- Rationale: it finds a solution whenever one exists (feasibility is exact), so a refusal means the anchors truly
  cannot be joined under the rules; noise gives seed variety.
- Alternatives: forward checking (node budget can fail on feasible problems), beam (not complete).

## R2. Anchors between beats
- Decision: subtract anchor spans from grid cells; keep the free remainders as cells with the cell's allowed set.
- Rationale: keeps the anchor exact and the grid otherwise unchanged.

## R3. Infeasible chord-tone restriction
- Decision: one retry with the scale on strong beats.
- Rationale: a musician's anchors may sit beside chords whose tones are out of leap reach; the retry keeps the
  stronger rule when it can.
