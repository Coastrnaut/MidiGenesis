# Research: MG-2833

## R1 Where the persisted run id is read
- Decision: `studio album record` lists places; the place of kind `run` is named `auto-album/run-N` (it is found from the
  stored branches, then `auto album-status`). `studio branch list` must carry the same branch.
- Rationale: both read only what the project stored; neither uses the run's printed result.

## R2 What "compare log events" means
- Decision: the JSON text of `result.records` and the list of `step.kind` values, plus `result.chain.intact`.
- Alternatives: comparing whole envelopes (they may carry paths that differ between the copy and the original).
