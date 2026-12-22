# Data Model: MG-2969

## Project metadata (existing `.mgproj` JSON, `metadata` object of strings)

| key | when written | value |
|---|---|---|
| promptKey | `--prompt` and `--project` (existing) | the printed `prompt key: ...`/`notice: key not stated; ...` line |
| promptTempo | `--prompt` and `--project` (existing) | the printed tempo line |
| promptConflicts | `--prompt`, `--project` and at least one conflict (new) | the printed `conflict: ...` lines joined with `\n`, no trailing line feed |

No other entry changes; projects of conflict-free prompts keep their bytes.
