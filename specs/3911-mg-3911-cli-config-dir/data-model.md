# Data model: MG-3911

| File | Field | Value |
|---|---|---|
| `consent.json` | `claude_config_dir` | the path as set; absent when the variable is not set or empty, or the arm is not a Claude Code arm |
| attempt `record.json` | `claude_config_dir` | the same path; absent in the same cases |

`run.json` and the plan hash do not change. An earlier `consent.json` without the field means "not set".
