# Contract: usage-read folder limit (MG-4108)

## Codes (a run's usage reading fails with one of these; the factory pauses and sends nothing)

| Code | When | The message names |
|------|------|-------------------|
| `cli.usage.folder_limit` | 8 or more failures in a row and the 30 minutes are not over | the failures in a row, the due time (UTC and EST), "wait, or enter a reading with `factory usage --run DIR --five-hour P --weekly P`" |
| `cli.usage.reader_model_reply_suspected` | the folder stop is set (also for the lane whose read set it) | when and by which lane it was set, the failures in a row, "check usage-log.jsonl for the possible send, then run `midigenesis_ws factory usage --clear-suspected`" |
| `cli.usage.start_record_unwritable` | the start record could not be written | the shared file's name, the write error, "make the folder writable or enter a reading by hand"; nothing was started |
| `cli.usage.reader_failed` | MG-3929 cases (a failure counted against the run, waiting too long) | as in MG-3929, plus the failures in a row |

`cli.usage.folder_limit`, `cli.usage.reader_model_reply_suspected` and `cli.usage.start_record_unwritable` are not
retried by the factory host's retry loop.

## Command

`midigenesis_ws factory usage --clear-suspected [--fake-claude PATH]`: removes the folder stop of the login the runs
use (its Claude Code settings folder, `CLAUDE_CONFIG_DIR`), under the shared file's write lock; prints
`folder stop cleared: the failed-read count stays as it was, and the next run may start one usage read` or
`no folder stop was set` (exit 0; an unknown option or an unwritable file: exit 2 with a JSON error); writes one line to
the share folder's start log (`mg.cli_usage_read_start/1` with `reason` "folder stop cleared by a person (...)"); starts
and sends nothing. `--run` is not needed for this form.

It also removes the stop file beside the state file (`<state file>.stop`, FR-019). When the state file cannot be read,
also when it became unreadable while the command waited for the write lock, nothing is cleared (exit 2,
`cli.usage.state_unreadable`, MG-4198 FR-007).

## Start log

Each start record also goes to `midigenesis-claude-usage-starts.jsonl` (MG-3929 line, now with `n`); a counted dead
record adds a line with `reason` "start record counted as a failure (no end after the read limit)".
