# Research: MG-478 Task queue controls

## Hard prerequisites and skip

- Decision: skip only when no unfinished task depends on the task (transitively); otherwise refuse and name them.
- Rationale: S862 (Airflow all_success: a skipped upstream task makes downstream tasks skip) and S863 (GitHub Actions:
  a skipped needed job skips its dependents down the chain). MG-358 readiness is all_success, so a skipped prerequisite
  would strand its dependents.
- Alternatives: automatic cascade (rejected: cancels unnamed work); treating skipped as satisfied (rejected).

## Reorder rule

- Decision: swap with the nearest pending task in the direction, refused if any passed-over task is on a dependency
  path with the moved task.
- Rationale: S863 - only unrelated jobs may run in any order; the queue must stay a topological order because sessions
  are rebuilt in queue order.

## Retry of uncertain requests

- Decision: explicit acknowledgement required.
- Rationale: S791 (reused; idempotent requests: a retried request without an idempotency key may be processed twice);
  MG-357/MG-494 rule that uncertain outcomes are never retried silently.

## Durable reorder

- Decision: rewrite the `queue` field of the two task plan records and append a `task.queue_move` event in one
  transaction; no migration.
