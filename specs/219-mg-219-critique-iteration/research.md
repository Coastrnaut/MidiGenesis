# Research: MG-219 Critique iteration

## Decision 1: Accept by measured finding load, report honestly

- **Decision**: the acceptance measure is the critic's total absolute deviation over its findings (finding load), with
  a margin and a non-growing finding count; all values are reported as measured symbolic deltas.
- **Rationale**: the internal critic is a feedback mechanism, not a validated judgment of value (S036); results are
  candidates for the user's audition, never quality claims (S063). A lower deviation load means "closer to the typical
  values of the registered metrics", nothing more.
- **Alternatives**: a weighted objective score (needs validated weights); provider judgments (not measurable, not offline).

## Decision 2: Private copies, combined proposal for rollback

- **Decision**: the loop works on a private project; accepted operations are kept in order; any accepted round can be
  turned into one combined MG-202 transaction that reproduces it.
- **Rationale**: the user approves one reviewable change; rollback is choosing an earlier round; no shared state churn.
- **Alternatives**: staging each round (stale chains, many approvals); an undo stack on the shared state (bypasses review).

## Decision 3: Bounded by rounds, stagnation, provider calls, tokens and time

- **Decision**: rounds 1..8, patience 1..3, provider calls 0..8 and tokens 0..16384 for the whole iteration (the loop
  stops when spent), optional time budget.
- **Rationale**: "no unbounded autonomous calls"; budgets mirror MG-176 limits.
- **Alternatives**: continuing offline after the provider budget (hides that the configured mode ended).

## Sources

S036, S063 per the register map for MG-219.
