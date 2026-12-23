# Research: MG-4169

## R1 Which read gives the whole plan history?
- Decision: `StoreReader::eventsFor(subject)` with the workspace id (store.h:427, oldest first).
- Rationale: plan records always carry the workspace id as subject (appendRevision/appendDecision); the read is
  indexed in SQLite (events_subject) and returns every record of that subject, so no earlier plan record can fall
  out of a window. PairwiseJudge::history already reads its records this way (pairwise_judge.cpp:865).
- Alternatives: raise the cap (still cuts off later); a new kind-filtered store query (needs a new store method in both
  stores; not needed for correctness).

## R2 What happens when the read fails?
- Decision: the whole operation fails with `orch.plan.history_unreadable` and the store's reason (AC-2).
- Rationale: a partial list would hide plans without a word.
- Alternatives: show the plans read so far with a warning (rejected: the read is all or nothing in both stores).

## R3 How is AC-2 reached in a test?
- Decision: a memory-store test hook that makes `eventsFor` refuse, set like the existing commit hooks.
- Rationale: both store reads are all-or-nothing; only a hook makes the refusal reproducible offline.
