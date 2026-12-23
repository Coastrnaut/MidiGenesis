# Data model: MG-3908

**Usage-log line** `mg.cli_usage_reading/1` (one per read, unchanged schema id; fields added, none removed):

| Field | When | Value |
|---|---|---|
| `auth_mode` | every line | `subscription`, or `api_key_set` when an API-key variable refused the read |
| `at_utc` | every line | the read's time, `YYYY-MM-DDTHH:MM:SSZ` |
| `exit_code` | every line | the exit code, or null when not started or not ended normally |
| `possible_send` | code `cli.usage.reader_model_reply_suspected` | `true` |

**Reader codes**: `cli.usage.reader_failed` (retried in the factory), `cli.usage.reader_model_reply_suspected` (new,
never retried), `cli.usage.api_key_set` (never started), `cli.usage.bad_argument`, `cli.usage.log_unwritable`.
