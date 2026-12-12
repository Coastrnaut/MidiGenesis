# Research: MG-1276

## Decision 1: reuse MG-373 for the concurrent arm
- Decision: run the concurrent arm through `runParallelBatch` in a private in-memory workspace.
- Rationale: the arm then measures the product's real parallel path (single writer, MG-1237 context check).
- Alternatives: hand-rolled threads (rejected: would not test the real merge path).

## Decision 2: merge check reference
- Decision: StagedMerge with current = base envelope, proposed = arm envelope; `semanticFindings` gives findings of the
  arm absent from the base. Rationale: the base has no notes, so every finding comes from the arm's writing.

## Decision 3: offline guard
- Decision: `provider.isMock()` must be true for both run and dry plan; otherwise `orch.realise.not_offline` before any
  send. Rationale: AC-2; a paid arm needs a separate owner-approved protocol.

## Decision 4: role per track
- Decision: by track name/channel (spec clarification); TaskKind Bass/Motif/Rhythm/Orchestration with the matching
  `roleForTaskKind` role so the TaskGraph accepts the tasks; all tasks whole-song and independent.
