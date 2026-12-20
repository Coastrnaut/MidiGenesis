# Quickstart: MG-3769 validation

Prerequisites: a Release build of `midigenesis_ws`, `midigenesis`, `mg_core_tests` (the fake Claude Code program) and
`mg_qt_tests` (the test program), Ninja preset `agent-ninja-release`.

## Automated

```text
ctest --preset agent-ninja-release -R "^cli\.factory_(auto_usage|cli_route)$"
```

`cli.factory_auto_usage` covers:

1. AC-1: 3-cell run with a planted report (10% / 20%) and `--auto-usage`: exit 0, 3 sends, each record's budget has
   usage_source `reader`, usage_before, usage_after, settled true; `usage-log.jsonl` has 6 ok lines.
2. AC-2: a planted weekly 79% after one send: exit 5 `cli.usage.weekly_stop`, no further attempt; a planted five-hour
   figure at the arm's pause limit: exit 4 `cli.usage.five_hour_pause`, no attempt.
3. AC-3: a report exiting 1, an unparsable report, and an API-key variable: each exit 4 `factory.usage_unknown`, no
   attempt folder.
4. AC-4: without the flag and with a planted report: exit 4 `factory.usage_unknown` as before, no usage log; the
   Qt-free `midigenesis` refuses the flag with exit 7.
5. AC-5: the runs above under a fake HOME/USERPROFILE/APPDATA holding `.claude/.credentials.json` with a canary: the
   canary text appears in no output, log or record; the file's bytes and modification time are unchanged.

`cli.factory_cli_route` (MG-3656) passes unchanged (AC-4).

## Manual (owner's machine, real Claude Code; not part of the tests)

```text
midigenesis_ws factory run --arm ARM.json --pool POOL.json --run DIR --auto-usage
```

Expect one `usage-log.jsonl` line before and after each send; the run continues without typed readings while under
the limits.
