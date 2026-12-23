# Data Model: MG-4108

## Shared file `midigenesis-claude-usage-shared-v3.json` (schema `mg.cli_usage_shared/3`)

Its own name (FR-016): the /2 drop's `midigenesis-claude-usage-shared.json` is never read or written.

MG-3929 fields unchanged: `schema`, `login_sha256`, `reading?`, `failed_at?`, `failure_reason?`, `failed_reads`,
`failed_reads_at_success`, `extra_usage_at?`. New:

| Field | Type | Meaning |
|-------|------|---------|
| `next_read_due` | integer s (0: none) | set with a failure when failures in a row reach 8 or more: that failure's time + 1800 |
| `open_start` | object or absent | `{n, at, lane, pid}`: read number n (`start_seq` after this start), start time, lane, process id |
| `start_seq` | integer | number of read starts written so far (n of the next start is `start_seq + 1`) |
| `model_reply_stop` | object or absent | `{at, lane}`: the first suspected model reply; no expiry |

- Failures in a row = `failed_reads - failed_reads_at_success` (never below 0).
- The parser still accepts /2 text (with `start_seq` 0, no `open_start`, no `next_read_due`, no stop); the route reads
  only the /3 file name, so this matters only for a /2 text placed under the new name.

## Decision `UsageStep` (input: file, this run's charged count, now, hold, read limit)

In this order:

1. A valid reading (MG-3929 rules, and not older than `open_start.at`) or extra usage → **Use**.
2. `model_reply_stop` present → **Stopped** (`cli.usage.reader_model_reply_suspected`).
3. Uncharged failures (`failed_reads > max(charged, failed_reads_at_success)`) → **Charge** (MG-3929).
4. `open_start` present and `now - at <= read limit + 30` → **Wait** (a read is running).
5. `open_start` present and older → **CountDead** (the looking lane counts it as one failure, then decides again).
6. Failures in a row ≥ 8 and `now < next_read_due` → **FolderLimit** (`cli.usage.folder_limit`).
7. `failed_at` within the 60 s hold → **Wait**.
8. Otherwise → **Read** (write the start record first; if it cannot be written → `cli.usage.start_record_unwritable`).

## State of one read

`no record` → (start written) `open` → (success) `closed, count 0, due 0` | (failure) `closed, count + 1, due set if
≥ 8` | (suspected reply) `closed, count + 1, stop set` | (lane died) `open, older than limit` → (next look) `counted`.
