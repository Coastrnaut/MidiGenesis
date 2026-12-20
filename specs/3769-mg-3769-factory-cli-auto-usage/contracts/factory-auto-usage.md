# Contract: `factory ... --auto-usage` (MG-3769)

## Command lines

```text
midigenesis_ws factory run        --arm ARM.json --pool POOL.json --run DIR [...] --auto-usage
midigenesis_ws factory rerun      --arm ARM.json --pool POOL.json --run DIR --cell N [...] --auto-usage
midigenesis_ws factory interleave --plan INTERLEAVE.json --out DIR [...] --auto-usage
```

`--auto-usage` is a flag (no value). It is accepted with `plan` and `--dry-run` and does nothing there (nothing is sent
or read). `--detach` passes it on to the detached runner.

## Behaviour

| Situation | Result |
|-----------|--------|
| flag absent | unchanged: typed `factory usage` readings only; no usage report started; no usage-log.jsonl written |
| report figures valid, weekly < 79, five-hour < pause limit | the send starts; after it, a second report settles the budget |
| weekly ≥ 79 | run stopped, `cli.usage.weekly_stop`, exit 5, no send |
| five-hour ≥ the arm's pause limit | run paused, `cli.usage.five_hour_pause`, exit 4, no send |
| report fails, times out, cannot start, unparsable, or the log cannot be written | run paused, `factory.usage_unknown`, exit 4, no send |
| an API-key variable is set | no report started; log line `cli.usage.api_key_set`; run paused `factory.usage_unknown`, exit 4 |
| after-send report fails | record settled false; run paused `factory.usage_unsettled`, exit 4 (as today) |
| Qt-free `midigenesis factory run|rerun|interleave --auto-usage` | refused `factory.route_unavailable`, exit 7, naming midigenesis_ws |

## The report run

Program: the factory's Claude Code program (`--claude PATH` or `claude` on the PATH; with `--fake-claude PROGRAM` the
test fake). Arguments: MG-3662's `usageReportArgs()` only. Environment: `buildCliEnvironment(parent, program test
settings, 0)`, the same as the factory route's sends. Standard input closed. Limit 90 seconds, then the child is ended.
Only standard output is read. No other file is opened; Claude Code's credentials, settings and the folders `~/.claude`
and `%APPDATA%` are never read (FR-006).

## Records

Attempt record `budget`: `usage_source: "reader"`, `usage_before`, `usage_after`, `settled`, `source_documented: false`.
Usage log: `<run>/usage-log.jsonl` (interleave: `<out>/usage-log.jsonl`), one `mg.cli_usage_reading/1` line per report
attempt.
