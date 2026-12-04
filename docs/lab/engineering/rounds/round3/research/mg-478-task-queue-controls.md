# MG-478 Task queue controls: research notes

Round 3 research note. Two new sources (S862, S863) and one registered source (S791) inform MG-478; all are recorded
in docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S862 | Apache Airflow documentation, DAGs | Control Flow: Trigger Rules; Branching | By default a task runs only when all upstream tasks succeeded; a skipped upstream task makes its downstream tasks skip too. | MidiGenesis readiness works like all_success, so skipping a prerequisite would strand its dependents: refuse and name them. | Automatic cascade (rejected: cancels unnamed work); treat skipped as satisfied (rejected). | `core.queue_controls` skip oracle |
| S863 | GitHub Docs, Using jobs in a workflow | Defining prerequisite jobs | A failed or skipped needed job skips its dependents down the chain; unrelated jobs may run in any order. | Only tasks with no dependency path between them may change order; the queue stays in dependency order. | Free reordering (rejected); reorder by changing dependencies (rejected: plan editing). | `core.queue_controls` move oracle |
| S791 | Stripe API reference, Idempotent requests (reused) | Idempotent requests | A request retried without an idempotency key may be processed twice. | An uncertain task may already have been sent and charged; retrying it needs the person's acknowledgement. | Silent retry (rejected). | `core.queue_controls` retry matrix |

Decisions without an external source:

- Skip is the existing person cancel with reason "skipped by the person"; no new lifecycle state.
- A reorder rewrites the queue positions of the two swapped tasks and appends one `task.queue_move` event in one
  transaction; the queue version (order, states, transition counts) protects against stale changes.
- Active, paused and interrupted sessions allow every control (the lifecycle service accepts the person's moves then).

Limitations:

- The panel is undocked; no screen-reader session was performed (automation only).
