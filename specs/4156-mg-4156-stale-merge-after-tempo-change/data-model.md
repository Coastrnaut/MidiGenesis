# Data model: MG-4156

No stored data changes. Two answers change.

## Stale check (in the answer of `studio proposals accept`)

| Field | Values | When |
|-------|--------|------|
| `status` | `passed`, `not_needed` (as before), `skipped` (new) | `skipped`: no `--merge-stale`, and the merge's common version is not the head |
| `proposal_base` | revision id | always when the object is present |
| `head` | revision id | always when the object is present |
| `note` | text | only with `skipped`: "the head moved since the proposal was made; the check of changes around it and of clashes was not run; run it with --merge-stale --base <proposal_base> --dry-run" |

The object is absent when the head did not move and `--merge-stale` was not given (as today).

## Proposal check verdict (`studio proposals check`)

| Case | state | code |
|------|-------|------|
| only the song changed the tempo | `fits` | "" |
| both changed the tempo differently | `conflict` | `ws.merge.conflicts` |
| a metre change around the proposal | `stale` | `ws.proposal.context_stale` |

## Tempo of a version

The full list of tempo changes (tick, microseconds per quarter) and whether a tempo was declared; two versions have "the
same tempo" when both are equal (the MG-3563 comparison). A tempo clash needs two different lists; the declaration alone is none.
