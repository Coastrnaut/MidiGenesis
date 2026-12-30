# Contract: finished parts without a joined draft (MG-5362)

Extends `specs/373-mg-373-parallel-role-execution/contracts/parallel-roles.md` and MG-1237's `context-stale` contract.

`runParallelBatch`, for every value of `storeJobCandidates`:

- It returns without a stored joined draft only after it tried to store each finished part that had no candidate.
- An error keeps the code of the first failed read or write. With at least one finished part its message ends with W1:
  "; N of M finished parts were kept as candidates", for M = 1 "; N of 1 finished part was kept as a candidate".
- `baseMoved`: outcomes, order and `digest()` as before; each `merged` job names its `candidateRecordHash`.

`runFullSongWorkflow`, `midigenesis_ws compose` and the assistant's compose tool after a moved draft:

- `outcome` is `incomplete`, `complete` is false. The finished ranges stand in `missing_parts` with `"reason": "draft_moved"`, `"paused": false` and
  `"code": "orch.parallel.base_moved"`; the ranges not asked for with today's reason for a stopped song.
- The line for a person: "TRACK, bars A-B: " and W2, "finished, but the draft was changed meanwhile; kept as a candidate", then the code in brackets as for other reasons.
- `stopped_at` stays empty: no service declined anything.
- The exit code is the one of an incomplete song, as today.
- The named draft is its newest version.

Unchanged: requests, budgets, consent, stored formats, every answer without a fault.
