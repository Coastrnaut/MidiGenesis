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
| `claude-api/budget-journal.jsonl` | `projects/*/calls.jsonl`; a decision | `start_new_cost_record` |
| `claude-api/projects/<song>/calls.jsonl` | not asked: a missing list has no call to resend | none: put back a copy, or a new request |
| `<run>/run.json`, cap | the approval names a cap | new plan and approval |
| `<run>/cells/*/attempt-*/record.json` | the attempt folder | new approval with the list `lost_records` |
| `<run>/release.json` | not asked: without the file the batch waits for its release, as today | `release_again` |

## Decision line, `<file>.decisions.jsonl`

`schema` ("mg.guard_decision/1"), `file` (name only), `decision`, `details`, `at` (ms). Details of `start_new_cost_record`: `file_was`
(missing or unreadable), `reason`, `booked_micros`. The line is on the disk before anything else changes.

## Lost record in the approval

`lost_records`: a list of `cell`, `attempt`, `why`. The approval covers these attempts only.
