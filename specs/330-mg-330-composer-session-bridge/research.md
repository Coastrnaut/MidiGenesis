# Research: MG-330 Composer session bridge

Sources: S524 (Qt Model/View Programming). Note: docs/round3/research/mg-330-composer-session-bridge.md.

- Decision: session state in a service object that outlives panels; panels are views. Rationale: S524 - separating
  data from presentation lets several views share one model and stay consistent through signals; destroying a view does
  not touch the model. Alternative: hide the panel instead of destroying it (state still dies with the panel, and cannot
  survive a studio restart).
- Decision: persist outcomes (staged candidates, statuses, base token) rather than coordinator internals. Rationale:
  autocreator.md section 5 (persist validated candidates and decisions; resume from committed boundary; no automatic
  network on reopen) and section 6 (truthful statuses: interrupted). Alternative: serialize the coordinator (deferred to
  MG-357+ durable task DAG).
- Decision: restored approvals use the stored candidate and recorded base token. Rationale: same stale/lock/hash
  guarantees as MG-327/MG-329 (S523 via MG-329).
