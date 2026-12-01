# Research: MG-374 Critique revision loop

Source S744 (note `docs/round3/research/mg-374-critique-revision-loop.md`); reused S331/S332 (co-creation studies:
measured feedback and partial regeneration) through the MG-219 research, and S580 (tool-use pricing).

## Decision 1: one durable record per evaluated round, written after the candidate

- Decision: the kept candidate is stored first (idempotent), then the round record; resume restarts at the first
  round without a record.
- Rationale: the event log is the durable truth of progress (S744: event sourcing keeps every change as an event and
  rebuilds state by replay); an idempotent candidate identity removes duplicates when a crash falls between the two.
- Alternatives: one transaction for both (rejected: the candidate store owns its own transaction and branch creation);
  in-memory loop with a final summary (rejected: loses work on crash).

## Decision 2: citations recomputed before saving

- Decision: findings cite measured values that are recomputed from the version before they are saved.
- Rationale: autocreator section 6 requires findings linked to bars and symbolic metrics reported separately from
  taste; a model may misquote tool output, so values are checked, not trusted.

## Decision 3: in-process evaluation tools

- Decision: the three tools mirror the registry's evaluate.* semantics on the loop's in-memory versions.
- Rationale: the registry versions require an opened file-workspace project, which the role tool sets exclude
  (MG-361 admission); the same analysis functions are used.
