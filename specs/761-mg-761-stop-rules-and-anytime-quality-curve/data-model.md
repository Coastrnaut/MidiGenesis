# Data model: MG-761

| Entity | Fields | Rules |
|---|---|---|
| StopRules | patience (>= 1, default 2), margin (finite, >= 0, default 0.01), maxIterations (1..64, default 8), evaluationBudget (>= 1, optional), sessionBudget (default on), cancel flag | frozen defaults before E29 |
| LoopObjective | satisfied, guardViolations, chebyshev | lexicographic; a tie is no improvement |
| AnytimeRecord | iteration, evaluations, providerCalls, inputTokens, outputTokens, costMicros (0 for mock), costLabel (offline/mock), elapsedSeconds, bestSatisfied, hardTotal, families, bestRevision, objective | one per iteration; counters and bestSatisfied non-decreasing |
| StateCheck | status (ok, mismatch, not_applicable), selected, stored, recordedSatisfied, recheckedSatisfied | ok iff stored == selected and counts equal |
