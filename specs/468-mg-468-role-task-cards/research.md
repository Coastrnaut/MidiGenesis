# Research: MG-468 Role task cards

Sources S841 (NN/g cards), S842 (HAX guideline 11); notes in docs/round3/research/mg-468-role-task-cards.md.

## R1 Card or table

- Decision: one card per task in a vertical list (heterogeneous fields per task: some have results, attempts, models,
  others none), with a role filter for comparison within a role.
- Rationale: S841 - cards suit heterogeneous items browsed rather than searched; their weakness (comparison, scanning)
  is offset by the fixed line order on every card and the filter.
- Alternatives: a wide table (homogeneous columns, many empty cells); one dialog per task.

## R2 Local explanation of each result

- Decision: every card states where its result came from (offline algorithmic, mock provider, model label with profile,
  model not recorded) and the last recorded reason; no model reasoning is shown.
- Rationale: S842 - local explanations of individual outputs; present properties of outputs; avoid over-trust.

## R3 Read boundaries

- Decision: one reader for session, attempts, journal, ledger and budget rows; released before per-task candidate
  reads (adapter allows one open transaction per connection; same rule as `loadCandidate`).
- Alternatives: a new store query joining everything (schema change; not needed).

## R4 Usage and cost

- Decision: sum only reported usage; count unknown attempts; currency label from the session budget row; micro-units
  printed exactly. No remaining-budget or cost estimate (MG-463 owns the cost view).
