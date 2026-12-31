# Data model: job object failure refuses the call (MG-4698 part 1)

No new stored file. Two existing records gain values.

## Call result (CliRunResult, Qt layer)

| field | refused for a failed job step | program ended by itself before the job step |
|---|---|---|
| started | false | true |
| end | refused | exited |
| exitCode | -1 | the program's own code |
| failure.kind | unsupported | as today for that exit |
| failure.code | `cli.job_object` | as today (never `cli.job_object`) |
| failure.message | contains "nothing was sent"; adds "the program could not be ended" if it still ran after 5 s | as today |

Transitions of one call: started → job step → (joined → request written → read as today) | (failed and ended by itself →
read as today) | (failed and running → program ended → refused).

## Factory cell attempt record (existing schema)

| field | value for `cli.job_object` |
|---|---|
| outcome | refused |
| category | job_object |
| action | pause |
| reached model | false |
| next step | "nothing was sent: this computer could not start Claude Code in a way that lets the program end it safely; then factory rerun N; factory run goes on with the cells that were not sent" (N = the cell; the rerun text is the run's existing one) |

Cells after the refused one get no attempt record while the run is paused.

## Test seam values (fake program only)

| place | name | values |
|---|---|---|
| ClaudeCliConfig | testJobFail | 0 none; 1 the step fails while the program runs; 2 the step fails after the program ended by itself |
| FactoryCliRouteFacts | testJobFailCell, testJobFailMode | the cell number (0 none) and 1 or 2 |
| factory host | `--fake-job-fail N`, `--fake-job-fail-after-exit N` | song N |
| fake program | `FAKE_CLAUDE_MODE=exit_now:N` | exits with N before reading standard input |
