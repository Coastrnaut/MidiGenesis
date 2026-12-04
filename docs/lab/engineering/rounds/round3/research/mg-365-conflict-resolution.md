# MG-365 Conflict resolution: research notes

Round 3 research note. New source S634 is registered in docs/lab/engineering/research/sources.json and source-register.md (read live
on 2026-11-30 as a read-only page fetch; claims paraphrased). S520 (optimistic offline lock) and S633 (declared
prerequisites, MG-364) are reused.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S634 | git-rebase documentation | DESCRIPTION | Commits are replayed in order onto a new base; on a conflict the rebase stops for the user to resolve and continue, skip or abort. | Replay a proposal onto the newer version when nothing collides; stop with every reason otherwise. | Discard stale proposals; automatic three-way merge (forbidden). | `test_conflict_resolution` disjointCandidateIsRebasedAndApprovable, conflictsAreStagedForReview. |
| S520 | Optimistic Offline Lock | Pattern description | A write prepared against an older version is rejected. | The original candidate stays refusable as stale; only the rebased one can be approved. | Last writer wins. | disjointCandidateIsRebasedAndApprovable (stale refusal of the original). |

Design notes: conflicts extend the MG-206 footprint merge (cell-level write overlap via `overlapCells`) with stable
note ids, MG-364 read dependencies, locks, constraints, plan and track presence; a rebase reruns every MG-362 check on
the current version; records are append-only events. Limitations: cell-level overlap is conservative (two edits in the
same bar of a track always conflict); no musical quality claim.
