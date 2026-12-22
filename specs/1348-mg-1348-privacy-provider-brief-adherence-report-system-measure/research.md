# Research: MG-1348

## R1 Number of calls
`opts.maxIterations = maxTurns` and `opts.finalTurnWithoutTools = true` (studio_roles.cpp:231-233): the loop may send one
more request after the last tool turn (toolloop.h:72-76). Decision: calls = maxTurns + 1. Alternative maxTurns: rejected,
it understates the bound.

## R2 What is a bound
Output per call is capped by max_tokens, so calls x max_tokens bounds output tokens and the output part of the cost.
Input grows with tool results and the estimate is a character heuristic (budget.h:53-57), so input stays an estimate.

## R3 Text output
Without `--json` the studio prints the result JSON (studio_core.cpp:587-590); the line is therefore in the text output
without a separate renderer, and the test reads both forms.

## R4 Planted faults (modes of the check only)
- W1 the worst case without `upper_bound` (the check removes the field from the answer before its assertions run the
  "line present" rule) -> fails.
- W2 calls = maxTurns (the check recomputes expectations with the wrong count and compares) -> mismatch -> fails.
