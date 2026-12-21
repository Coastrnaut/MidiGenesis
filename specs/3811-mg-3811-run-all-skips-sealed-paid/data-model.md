# Data model: MG-3811

## Status row of a skipped entry (summary.json `entries[]`)

| Field | Value |
|---|---|
| `id` | the entry |
| `status` | `not_run` |
| `reason` | `holdout_sealed`, else `paid_run_of_record`, else `depends on skipped <id>[, <id>]` |
| `skipped` | `true` |
| `skipped_dependencies` | only for a dependent: its direct dependencies that are skipped |

The plan row has decision `not_run` and the same reason. An entry that is sealed or paid itself keeps that reason, also
when it depends on a skipped one.

## Coverage

Present only when a full run holds a sealed or paid entry (summary, bundle manifest, reproduction, release).

| Field | Value |
|---|---|
| `registered` | entries of the set |
| `ran` | status `ran` |
| `reused` | status `reused` |
| `skipped` | number of `skipped_entries` |
| `not_completed` | all others: failed, blocked by a failure, changed entry text, or stopped by the self-check |
| `skipped_entries` | `[{"id", "reason"}]` in run order |

`registered = ran + reused + skipped + not_completed`. Beside the rows above, `skipped_entries` holds entries left out
for their cost class and entries blocked only by such entries.

## Guard to skip

Full set: every entry the guard holds sealed or paid is skipped. Named entry: the guard refuses, as in MG-2084.
