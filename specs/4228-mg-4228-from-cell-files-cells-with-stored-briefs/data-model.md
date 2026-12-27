# Data model: MG-4228

## The list of stored briefs (`mg.factory.sent-briefs/1`, unchanged, MG-3654 amendment 007)

`{schema, briefs: [{number, file, sha256, prompt_sha256, twist}]}`. The plan's `arm.sent_briefs` is the sha256 of this file.

## New in the song record (`mg.factory.song/2`), only for a plan with stored briefs

| Field | Value |
|---|---|
| `brief.sha256` | sha256 of the stored brief's bytes (for a pool brief: the pool's hash, as before) |
| `brief.seed` | the pool's seed, as before |
| `from_cell.brief.source` | `plan` |
| `from_cell.brief.file` | `brief.txt` |
| `from_cell.brief.sent_briefs_sha256` | the plan's hash of the list |
| `from_cell.brief.pool_brief_sha256` | the hash of the pool's brief of this cell |
| `from_cell.brief.twist` | the twist number; only when it is not 0 |

## New file of the song folder

`brief.txt`: the stored brief's bytes. The `send` event lists it with its sha256, so `factory record check` finds a later change.
