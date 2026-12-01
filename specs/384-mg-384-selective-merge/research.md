# Research: MG-384 Selective merge

Sources: S732 (new; git-merge-file). Notes: docs/round3/research/mg-384-selective-merge.md.

| Decision | Rationale | Alternatives |
|---|---|---|
| Three-way merge against the nearest common ancestor | A three-way merge applies the changes made since the shared base onto the current version and stops where both sides changed (S732) | Two-way overwrite (rejected: cannot tell who changed what) |
| No automatic side-wins for conflicts | The plan forbids automatic merge of conflicting notes, harmony, plan or locks | ours/theirs/union options (S732; rejected for conflicts) |
| Identity rather than lines | Notes and tracks carry stable IDs (MG-383) | Line/position merge of serialized scores (rejected: ID-unstable) |
| Locked material never taken from incoming | Locks protect accepted material (Round 3 lock invariants; service lock check as a second line) | Rely on the service refusal alone (rejected: the person would get one opaque refusal instead of a per-item list) |
| Renumber independently created notes | IDs are allocated from the same counter on both branches after the fork | Treat as add/add conflicts (rejected: they are unrelated notes) |
| Merge commit through the existing service merge kind | Two parents recorded, nothing rewritten, MG-378 metadata | A new merge table (rejected: migration) |
