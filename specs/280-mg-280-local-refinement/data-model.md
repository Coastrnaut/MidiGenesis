# Data model: MG-280

- **RefinementMethod**: hill_climb, beam, annealing, pareto.
- **RefinementConfig**: method; region (MutationTarget); ops (empty = all catalog operators); iterations 1..1 000 000; beamWidth 1..256; beamExpansions 1..256; initialTemperature >= 0; cooling in (0, 1]; seed; timeBudgetSeconds >= 0.
- **RefinementStep**: proposal index, op, applied, accepted, score, objectives, note.
- **RefinementResult**: method, best, initialScore, bestScore, initialObjectives, bestObjectives, front, frontObjectives (<= 64), proposals, accepted, rejectedByOperator, rejectedByConstraint, maxBeamSize, stopReason (iterations | budget | cancelled), bestTrajectory, log.
- **dominates(a, b)**: same non-empty size, a >= b everywhere, a > b somewhere.

Errors: `refine.bad_config`, `refine.constraint_violated`, `refine.invalid_result`, `mutation.unknown_op`,
`mutation.bad_target`.
