# Research: MG-485 Provider budget ledger

## R1 Serialization point for admission

- Decision: admission (read charges + open reservations, compare, insert) happens inside one store write
  transaction; in-process callers go through the MG-324 writer queue; separate handles rely on the store's exclusive
  write transaction (SQLite BEGIN IMMEDIATE takes the write lock at BEGIN, S376).
- Rationale: a check-then-insert outside one transaction is a race; the workspace already has exactly one writer.
- Alternatives: in-memory atomic counters (rejected: lost on restart, per-process only); SQL CHECK triggers
  computing sums (rejected: duplicated logic in two stores and hard to explain errors).

## R2 What is reserved

- Decision: one request, the MG-176 upper-bound input estimate, the request's max output tokens, and worst-case cost
  in integer micro-units when a user price exists; null cost = unknown. A cost limit with unknown cost refuses.
- Rationale: provider rate limits count requests, input and output tokens (S531) and are enforced by the provider
  only after the fact; the local reservation must be the worst case to make "cannot overspend" true.
- Alternatives: reserving expected (not worst-case) usage (rejected: admits overspend under races).

## R3 Charging and uncertainty

- Decision: reported usage replaces the reservation on settlement; missing usage, failed-after-send and uncertain
  attempts stay charged at the reservation; failed-before-send releases it. Interrupted attempts become uncertain.
- Rationale: autocreator.md section 6 ("conservative reservation for uncertain outcomes"); a crash around dispatch
  cannot prove a request was not sent.

## R4 One session budget per label

- Decision: unique partial index on `provider_budgets(session_label) WHERE kind = 'session'` and unique
  `(parent_id, role)` for role budgets (S530: a UNIQUE partial index enforces uniqueness over the indexed rows only).
- Alternatives: application-only uniqueness (kept as well, for the in-memory store).

## R5 Integer money

- Decision: cost limits and charges are int64 micro-units of the user's currency label; conversion from the MG-176
  double estimate rounds up (ceil) for reservations and to nearest for reported costs.
- Rationale: exact sums and comparisons in SQL and C++; no float drift at the limit boundary.

Sources: S376 (SQLite BEGIN TRANSACTION), S530 (SQLite partial indexes), S531 (Claude API rate and spend limits).
