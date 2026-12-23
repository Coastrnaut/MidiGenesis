# Research: MG-2715

## R1 "Keep the best, not the last" in the repair phase
`GreedySelector::select` (autonomy_loop.cpp:324) only accepts a repair candidate that is lexicographically better than the
current draft song, so within the repair phase the draft head is already the best so far. Decision: FR-004 is new only for
the fresh phase (a fresh sample may be better or worse than the repair best); the test still asserts best-kept over a
scripted run whose round 3 is worse (guards against a regression to last-wins).

## R2 Fixed point signal
Decision: the loop keeps the set of revisions it has evaluated; when a repair iteration's candidate revision is in the set,
`LoopProgress::repeatedRevision` is true for the next rule check; `fixed_point` is checked after `budget_evaluations` and
before `patience`, only when `fixedPoint` is on. Alternative: compare objectives (rejected: equal objectives with different
songs are not a fixed point; patience covers them).

## R3 Revision cap vs max_iterations
`revision_cap` is checked before `patience` and stops only the repair phase (fresh samples may follow);
`max_iterations` keeps its meaning (the whole run's ceiling, default 8) and position. Validation: cap <= maxIterations.

## R4 Fresh phase
Runs only when `freshSamples` and a remaining evaluation budget exist and the repair stop was fixed_point, revision_cap or
patience. Sample k uses seed = run seed + k, offline realise and evaluate (no provider), anytime record with phase fresh.
Ends with `budget_evaluations` or `satisfied`. Best over all evaluated songs (ties earliest) is staged as final with a
`select` step when it is not already the draft head.

## R5 Outcome text
Outcome = repair rule, or `<repair rule>+<fresh end>` (e.g. `fixed_point+budget_evaluations`) when the fresh phase ran;
`LoopRun::freshOutcome` holds the second part; AC-3 alignment checks outcome, iteration count and last anytime record.

## R6 Planted faults
- R-a fixed_point never fires (MG-761 behaviour) -> ac01 fails (run continues past the scripted fixed point).
- R-b revision_cap ignored -> ac02 fails (four repair rounds run).
- R-c last fresh sample kept instead of best -> ac02 fails.
- R-d remaining budget not spent (fresh phase skipped) -> ac02 fails.
- R-e outcome names `budget_evaluations` alone while the last anytime record is phase fresh after a fixed_point stop -> ac03 fails.
- R-f defaults changed: an MG-761 script's steps differ -> ac03's default-replay case fails.
