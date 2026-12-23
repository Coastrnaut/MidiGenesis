# Research: MG-2980 per-role output budget

## R1 Relation to the shared budget and role shares (MG-1259, MG-3523)
- Decision: a separate output-token plan and guard; SharedBudget and its role shares are unchanged.
- Rationale: MG-3523 shares calls and total tokens between parallel jobs and moves rests; this feature fixes each role's
  output allowance before any send and shows it. Keeping them apart leaves stored batches and their tests unchanged.
- Alternatives: extend SharedBudget (rejected: changes a gated unit's contract).

## R2 Reduction rule
- Decision: greedy in plan order; reduce to the rest only when rest >= minimum; skip otherwise; a later smaller role can
  still be granted.
- Alternatives: proportional scaling (rejected: shrinks every role and hides which role was cut).

## R3 Refusal surface
- Decision: refuse with `ai::failedResponse(*this, ai::makeFailure(FailureKind::LimitExceeded, code, msg))`, the same
  surface SharedBudgetProvider uses, so callers already treat it as "budget refused, nothing sent".

## R4 Oracle
- Decision: one judge over planted plans (expected planned, granted, status, reason per role) and over a guard run
  (expected allow/refuse and mock call count); the planted faults (reason dropped, reduced shown as planned, guard that
  forwards an over-grant send) are judged by the same function.
