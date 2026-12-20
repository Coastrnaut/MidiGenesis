# Contract: mg_evidence composite-rank (MG-1900)

`mg_evidence composite-rank --candidates FILE (--profile NAME | --weights FILE) [--json]`

- Reads the pool and the weights (data-model.md); writes nothing.
- Exit 0 with the result (`mg.evidence.composite_rank/1`); text form: one line per candidate
  `<rank> <id> standing=<n> composite=<x.xxxx>` then `winner: <id>` or `winner: none (tie: a, b)`.
- Exit 2 (`evidence.usage.argument`): both or neither of --profile/--weights, missing --candidates.
- Exit 7: `evidence.composite.pool` (fewer than 2 or more than 500 candidates), `evidence.composite.profile` (fewer than
  two positive-weight terms, unknown profile, ungated range profile: the resolver's message), `evidence.composite.input`
  (bad schema, repeated id, non-finite value).
