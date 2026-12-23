# Contract: filled drum row

## Warning text

`the drum row stops inside a bar: S steps, bars here have B; filled with R rests to N bars`

With exactly one step over whole bars: `..., bars here have B, 1 step over (maybe a miscount); filled with ...`.
Numbers are in steps of the pattern. "1 rest" in the singular; "filled with rests" when a bar is no whole number of steps.

## `midi-export`

- standard error: `warning chart.count.bar_steps: line L: TEXT   [the line, at most 90 characters]`
- standard output: the summary counts it in `warnings=`
- exit 0; with `--strict-warnings` exit 5 and no file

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
