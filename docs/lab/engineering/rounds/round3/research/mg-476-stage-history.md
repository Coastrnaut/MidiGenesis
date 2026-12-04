# MG-476 Stage history: research notes

Round 3 research note. One new source (S855) and one registered source (S744) inform MG-476; both are recorded in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S855 | Microsoft Learn: Event Sourcing pattern (Azure Architecture Center) | Solution; Problems and considerations | The append-only store is the record; views are regenerated projections; events are immutable, timestamped and ordered. | The stage history is a projection of stored session events and branch checkpoints, identical after reopening. | Infer from task states (rejected); estimate times (rejected). | `core.stage_history` entries equal stored events; reopen byte-identical |
| S744 | Fowler, Event Sourcing | How it Works; temporal query | State at a point in time comes from replaying recorded events. | Stage rows come only from recorded stage changes. | Recompute from the score (rejected). | `core.stage_history` stage rows, no completion from tasks |

Decisions without an external source:

- Unknown session record kinds are listed by kind, never dropped or interpreted.
- Checkpoints belong to a session when on its branch and not older than its creation; a scan-limit note is shown if the
  event scan reaches its bound.

Limitations:

- No owner walkthrough of a days-later reopen was performed; the reopen is tested on the same store.
- No screen-reader session was performed.
