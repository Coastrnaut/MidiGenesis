# Contract: filled drum row

## Warning text

`the drum row stops inside a bar: S steps, bars here have B; filled with R rests to N bars`

With exactly one step over whole bars: `..., bars here have B, 1 step over (maybe a miscount); filled with ...`.
Numbers are in steps of the pattern. "1 rest" in the singular; "filled with rests" when a bar is no whole number of steps.

## `midi-export`

- standard error: `warning chart.count.bar_steps: line L: TEXT   [the line, at most 90 characters]`
- standard output: the summary counts it in `warnings=`
- exit 0; with `--strict-warnings` exit 5 and no file

## Other commands that read a chart

- standard error, one line for each row: `warning chart.count.bar_steps: line L: TEXT   [the line]`
- `kick-lock`, `chart lint`, `chart-extract`, `chart-write`, `chart-morph`, `chart-replace`: exactly so
- `chart check --identity`: `warning parent: chart.count...` or `warning candidate: chart.count...`
- `target`: `warning FILE: chart.count...`; `suggest`: the first 12 digits of the chart's SHA-256 follow in brackets, once for each chart of a run
- exit codes don't depend on it

## Results in JSON

- a list `warnings` of texts `chart.count.bar_steps: line L: TEXT   [the line]`, only when there is such a row
- `chart-extract`, `chart-write`, `chart-morph`, `chart-replace` and the same tools for AI clients: at the top; the lines are those of the
  chart in `source`, for an extraction those of the chart that was read
- `chart check --identity`, `chart.identity_check`: in `parent` or `candidate`
- `studio chart patch`, `chart.patch`: in `check`; the lines are those of the patched chart

## Song from one sentence

- the chart check of the run lists the row as a warning; no repair request
- window: `Warning: chart.count.bar_steps: line L: TEXT   [the line]` below the counts

## `factory post`

- prints `remark chart.count.bar_steps: line L: TEXT` for each row, after the state line; not with `--json`, where the record holds them
- state and exit code don't depend on it

## `factory rebuild` and the studio's rebuild

- song from one reply: standard error `warning chart.count.bar_steps: line L: TEXT; pattern P, section "S"` (`sections "S", "T"`; `in no
  section`); exit 0; the event's `data.remarks` holds the same texts without the word `warning`
- several replies or unknown: `factory.rebuild_chart`, exit 5, nothing written; the message ends with the reason in brackets
- studio: the text follows the status line and stands in the notes field

## `factory deliver`

- index note: `; 1 drum row filled with rests (line L, S steps, bar of B)` or `; N drum rows filled with rests (first: line L, S steps, bar of B)`

## Studio, song page

- column "Check": `; 1 drum row filled with rests` or `; N drum rows filled with rests`
- notes field: every remark, also for a song that is ready but not delivered

## Unchanged

- the stored reply and chart text
- the outcome and the reason of every join
- the re-proof of records from before this feature
