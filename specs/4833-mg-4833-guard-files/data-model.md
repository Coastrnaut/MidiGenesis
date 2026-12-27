# Data model

## States of a guarded file

| State | When | Sends |
|---|---|---|
| never there | no file and no other record of an earlier use | allowed, as today |
| readable | the whole file was read and its user finds nothing wrong | allowed, as today |
| unreadable | it can't be opened, is no file, is too large, is damaged, or a newer version wrote it | refused |
| gone | no file, and an earlier use is recorded or cannot be ruled out | refused |

From "unreadable" and "gone" there are two ways back: the file can be read again, or the person decides.

## Guarded files and their users

| File | Earlier use shown by | Decision |
|---|---|---|
| `claude-cli/cli-route.json` | seen in this window; `usage-log.jsonl`; `proof-budget.jsonl`; `projects/*/provider/claude-cli/calls.jsonl`; a decision | `start_new_settings` |
| `claude-api/projects/<song>/budget-journal.jsonl`, for this song and each other one | a call in the `calls.jsonl` beside it that is booked there; a `calls.jsonl` beside it that can't be read; a decision about it; a copy beside it: `<file>.quarantine` (its damaged lines) or `<file>.unreadable-1` (kept by a decision) | `start_new_cost_record`, for this record only |
| `claude-api/budget-journal.jsonl`, shared, of earlier versions | a call in any `projects/*/calls.jsonl` that is booked there; a `calls.jsonl` that can't be read, only while its song has no cost record of its own; a folder of all songs that can't be listed; a decision about it; a copy beside it: `<file>.quarantine` or `<file>.unreadable-1` | `start_new_cost_record`, for this record only |
| `<run>/run.json`, cap | the approval names a cap | new plan and approval |
| `<run>/run.json`, the plan (FR-021) | `events.log`; `runner.epoch`; the folder of an attempt | none here: the start is refused (`factory.mixed`) until a copy of the file is back; or a new plan in a new folder |
| `<run>/cells/*/attempt-*/record.json` | the attempt folder; a "start" line with this song and attempt in `<run>/events.log` | new approval with the list `lost_records` |
| `<run>/events.log`, start lines | `runner.epoch` or any attempt folder; a `log_lost` or `record_lost_accepted` line (cell 0, attempt 1) in a newer log | new approval with the list `lost_records` (cell 0, attempt 1 stands for the log) |
| `<run>/release.json` | not asked: without the file the batch waits for its release, as today | `release_again` |

## Decision line, `<file>.decisions.jsonl`

`schema` ("mg.guard_decision/1"), `file` (name only), `decision`, `details`, `at` (ms). Details of `start_new_cost_record`: `file_was`
(missing or unreadable), `reason`, `booked_micros`, `no_longer_counted` (what can't be read, as the question said it; empty when nothing). The line is on the disk before anything else changes.

## Lost record in the approval

`lost_records`: a list of `cell`, `attempt`, `why`. The approval covers these attempts only.

## A lost cost line

A call counts as missing in its cost record when its open line names a `reservation` that the record doesn't hold, or holds for another
call, and its `at` is not before the last decision about the record. The amount of a missing call counts in the new record.
