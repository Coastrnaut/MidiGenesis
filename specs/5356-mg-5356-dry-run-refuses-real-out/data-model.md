# Data Model: records in an output folder

## `mg_evidence run`

| File | Dry run's own when | Else |
|---|---|---|
| `result.json`, `manifest.json`, `.mg-run/state.json` | `mode` is `dry` | refused |
| `attempts.jsonl`, `deviations.md`, `result.md`, `runner-run.json` | empty, or one of the three above exists and all of them say `dry` | refused |

The same table holds for the folder of `--evidence-dir` (it never has a running state).

## `real_validation`

| File | Practice when | Not a run when |
|---|---|---|
| `result.json`, `summary.json`, `stages.json` | `mock` is true | never |
| `preflight.json` | `mock` is true | `dry_run` is true, or `recorded_amounts` is `not_read` |
| `cells.jsonl`, `cli-cells.jsonl`, `cli-usage.jsonl` | `mock` is true in the first row | never |
| `study.sqlite`, `aisong.sqlite` | the mark file beside it has `mock` true | never |
| `wire.jsonl`, `wire-claude.jsonl`, `wire-qwen.jsonl` | a practice record from above is there | never |

A dry run without practice answers refuses every run. One with practice answers refuses every run that isn't practice.
With a key check beside it, a dry run refuses every record, also one of practice.

New field: `dry_run: true` in `preflight.json`, written by a dry run only.
