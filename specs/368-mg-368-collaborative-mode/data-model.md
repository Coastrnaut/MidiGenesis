# Data Model: MG-368 Collaborative mode

## Milestone definition (event `collab.milestones`, subject = session, payload `mg.collab.milestones/1`)

| Field | Rule |
|---|---|
| `schema` | `mg.collab.milestones/1` |
| `version` | 1, 2, ... (newest counts) |
| `planDigest` | MG-367 digest of the plan the milestones partition |
| `actor` | `user` |
| `milestones` | 1..32 objects `{"name","tasks":[plan keys]}`, names 1..64 bytes, unique, no control characters; every plan key in exactly one milestone |

## Milestone state (derived)

| State | Rule |
|---|---|
| `locked` | an earlier milestone is not approved |
| `open` | earlier milestones approved, some task not final |
| `review` | earlier approved, every task final (succeeded or cancelled), no newer decision approving it |
| `approved` | newest milestone decision is approve |

Rejected / revise decisions keep the state `open` or `review` (the decision is listed).

## Staging record (event `collab.staged`, subject = session, payload `mg.collab.staged/1`)

`task`, `candidate` (record hash), `revision` (draft version produced), `author` (`agent:<role>`), `repeat` (bool).

## Hold (task transition)

`running -> waiting_approval` by the system with reason `held for review: <cause>`; cause one of `base_moved`,
`commit_refused:<code>`.

## Decisions

`mode.decision` (MG-367 schema) with `subject` `milestone` (field `milestone` = name) or `promotion` (fields
`baseRevision` = main head before, `resultRevision` = merge version, `candidate` empty).
