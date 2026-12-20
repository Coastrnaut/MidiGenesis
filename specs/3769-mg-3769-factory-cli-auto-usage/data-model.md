# Data model: MG-3769

## Usage reading (in memory)

| Field | Value with --auto-usage |
|-------|-------------------------|
| five_hour_percent | "Current session" figure, 0..100 |
| weekly_percent | "Current week (all models)" figure, 0..100 |
| read_at | seconds since the epoch when the report was started |
| source | `reader` |
| sends_seen | stamped by the runner for a before-send reading |

## Attempt record budget (record.json `budget`, existing fields)

| Field | Without the flag (unchanged) | With --auto-usage |
|-------|------------------------------|-------------------|
| usage_source | `entered` | `reader` |
| usage_before | the typed reading | the before-send reader reading |
| usage_after | null | the after-send reader reading |
| settled | false (run pauses `factory.usage_unsettled`) | true |
| source_documented | absent | false |

## Usage-log line (`usage-log.jsonl`, MG-3662 schema `mg.cli_usage_reading/1`)

One line per reader attempt, appended in the run folder (interleave: the `--out` folder):
`{schema, at, ok:true, five_hour_percent, weekly_percent, source:"claude /usage"}` or
`{schema, at, ok:false, code, reason, source[, api_key_variables]}`. Never the report text, never a variable's value.

## States

A failed reading → run `paused` (`factory.usage_unknown`, before a send) or `paused` (`factory.usage_unsettled`, after
a send). Weekly ≥ 79% → `stopped` (`cli.usage.weekly_stop`). Five-hour ≥ pause limit → `paused`
(`cli.usage.five_hour_pause`). All unchanged from MG-3656/3675.
