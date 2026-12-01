# Data model: MG-365 Conflict resolution

## Conflict reason

`{"kind":"write|id|read|lock|constraint|plan|track|recheck","detail":"Bass@10" | "note:12" | "harmony bars 10" | "tempo" | "plan" | "Tuba" | "ingest.lock"}`

## Rebase outcome

`unchanged | rebased | conflict` (an invalid recheck is a conflict with kind `recheck`), reasons, new candidate (rebased only).

## Events (subject = task id)

- `candidate.conflict`: `{"schema":"mg.conflict/1","record","checkedRevision","reasons":[...]}`
- `candidate.rebased`: `{"schema":"mg.conflict/1","record","checkedRevision","rebasedRecord"}`

## Concurrent proposals

`ConcurrentProposal{id, patch, reads}` -> `ConcurrentDecision{id, kept, conflictsWith, reasons}`, deterministic input order.
