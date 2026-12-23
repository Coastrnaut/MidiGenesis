# Contract: `mg_evidence job-timing` (MG-1326)

```text
mg_evidence job-timing record --marks FILE --run DIR [--json]
mg_evidence job-timing check --file FILE [--json]
mg_evidence job-timing show --file FILE
```

All three are offline: no program start, no network. Formats: data-model.md.

## record

Reads the marks file, builds the `mg.evidence.job_timing/1` record, runs the check on it and appends it as one canonical
JSON line to `DIR/job-timing.jsonl` only when the check passes. A failing record is not written.

| Exit | Code | When |
|------|------|------|
| 0 | - | record appended; prints `job timing: <job> attempt <n> recorded (<source>)` |
| 5 | `evidence.job_timing.<reason>` | the built record fails the check (reason as in data-model.md) |
| 2 | `evidence.usage` | option missing |
| 3 | `evidence.io.write` | the append failed (nothing partial is left: the line is written whole or not at all) |
| 7 | `evidence.job_timing.input` | marks file or run folder missing or unreadable |

A repeated (job, attempt) already in the file is refused (exit 5, `evidence.job_timing.duplicate`).

## check

Read-only. One output line per record: `<line>: ok` or `<line>: <reason>`, then `job timing check: <n> ok, <m> refused`.
Exit 0 when every line is ok, 5 when any is refused, 7 when the file is missing or unreadable. With `--json` the result
object is `{"schema":"mg.evidence.job_timing_check/1","lines":[{"line","job","attempt","verdict"}],"ok":n,"refused":m}`.

## show

Read-only. A fixed-width table, one row per record:

```text
job        attempt  job_ms  queue  provider  busy  write  other  source          mock
song-01    1        1550    300    1200      1200  50     0      measured        no
song-02    1        900     100    -         -     40     760    unavailable     no
song-03    1        -       refused: provider_copied
total (measured)    2450    400    1200      1200  90     760    unknown rows: 1 provider
```

A refused record shows no numbers. A run folder without `job-timing.jsonl` prints `timing: not_recorded` (exit 0).
Exit 7 when the named file exists but cannot be read.

## Reasons

`malformed`, `provider_copied`, `not_monotonic`, `provider_outside_job`, `parts_exceed_job`, `source_mismatch`,
`duplicate` (record only).
