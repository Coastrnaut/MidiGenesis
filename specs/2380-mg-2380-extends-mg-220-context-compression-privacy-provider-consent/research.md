# Research: MG-2380 part 1

## R1 Where the window comes from
- Decision: an input (optional). Provider capabilities carry no context window today; inventing one would be a guess.
- Alternatives: a built-in table of model windows - rejected (would go stale and is a guessed number).

## R2 Estimate
- Decision: the caller passes the estimate (MG-220 `ContextSummary.estimatedTokens`, bytes / 4); the line says "estimated".
